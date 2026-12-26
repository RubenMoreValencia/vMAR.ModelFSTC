#include "vmar_modelfstc/pipeline_vmar.h"
#include <math.h>
#include <float.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef struct {
    mf_pipeline_history *history;
    mf_external_fn external;
    void *user;
    size_t input,entities;
    double t0,tau,past,segment,last;
} channel;

static mf_status inputs(double t,double *v,size_t n,void *user)
{
    channel *c=user;
    if (n!=c->entities) return MF_ERR_ARGUMENT;
    if (c->external) {
        mf_status st=c->external(t,v,n,c->user);
        if (st!=MF_OK) return st;
    }
    double value=c->past;
    /* El extremo izquierdo y las etapas anteriores a la llegada de la
       primera muestra usan la prehistoria, incluso en el extremo derecho. */
    if (c->history && c->segment>=c->t0+c->tau) {
        double query=t-c->tau;
        double scale=fmax(1.,fmax(fabs(t),fabs(c->last)));
        double tol=16.*DBL_EPSILON*scale;
        if (query<c->t0 && query>=c->t0-tol) query=c->t0;
        if (query>c->last && query<=c->last+tol) query=c->last;
        mf_status st=mf_pipeline_value(c->history,query,&value);
        if (st!=MF_OK) return st;
    }
    v[c->input]=value;
    return MF_OK;
}
static mf_status source_value(const mf_compiled *m,channel *c,size_t source,
    double t,const double *x,size_t n,double *external,double *values,double *out)
{
    memset(external,0,c->entities*sizeof(*external));
    mf_status st=inputs(t,external,c->entities,c);
    if (st==MF_OK) st=mf_dynamic_values(m,x,n,external,c->entities,values,c->entities);
    if (st==MF_OK) *out=values[source];
    return st;
}
mf_status mf_vmar_pipeline(const mf_compiled *m,vmar_integrator method,
    const char *source_id,const char *input_id,double tau,double past,double max_step,
    mf_external_fn external,void *user,const double *times,size_t samples,
    const double *initial,size_t n,double *out,size_t cap,size_t *written)
{
    if (written) *written=0;
    size_t ns=0,entities=0;
    if (!m || !source_id || !input_id || !times || !samples || !initial || !out || !written ||
        mf_dynamic_shape(m,&ns,&entities)!=MF_OK || !ns || ns!=n ||
        samples>SIZE_MAX/n || samples*n>SIZE_MAX/sizeof(double) || cap<samples*n ||
        entities>SIZE_MAX/sizeof(double) || n>SIZE_MAX/sizeof(double) ||
        !isfinite(tau) || tau<=0 || !isfinite(past) ||
        !isfinite(max_step) || max_step<=0 || max_step>tau) return MF_ERR_ARGUMENT;
    for (size_t i=0;i<samples;++i)
        if (!isfinite(times[i]) || (i && times[i]<=times[i-1])) return MF_ERR_ARGUMENT;
    if (!isfinite(times[0]+tau) || times[0]+tau<=times[0]) return MF_ERR_ARGUMENT;
    size_t source=entities,input=entities;
    for (size_t i=0;i<entities;++i) {
        const mf_entity_spec *e=mf_compiled_entity_at(m,i);
        if (!strcmp(e->id,source_id)) source=i;
        if (!strcmp(e->id,input_id) && e->kind==MF_INPUT) input=i;
    }
    if (source==entities || input==entities || source==input) return MF_ERR_REFERENCE;
    for (size_t i=0;i<n;++i) if (!isfinite(initial[i])) return MF_ERR_DOMAIN;
    channel c={NULL,external,user,input,entities,times[0],tau,past,times[0],times[0]};
    mf_vmar_context *ctx=NULL;
    mf_status st=mf_vmar_context_create(m,inputs,&c,&ctx);
    size_t work_n=0;
    if (st==MF_OK) st=mf_vmar_workspace(method,n,&work_n);
    if (st==MF_OK && work_n>SIZE_MAX/sizeof(double)) st=MF_ERR_MEMORY;
    double *work=st==MF_OK?malloc(work_n*sizeof(double)):NULL;
    double *x=malloc(n*sizeof(double)),*next=malloc(n*sizeof(double));
    double *u=calloc(entities,sizeof(double)),*v=calloc(entities,sizeof(double));
    if (st==MF_OK && (!work || !x || !next || !u || !v)) st=MF_ERR_MEMORY;
    double initial_source=0;
    if (st==MF_OK) {
        memcpy(x,initial,n*sizeof(double));
        st=source_value(m,&c,source,times[0],x,n,u,v,&initial_source);
    }
    if (st==MF_OK) st=mf_pipeline_create(times[0],initial_source,past,&c.history);
    if (st==MF_OK) { memcpy(out,x,n*sizeof(double));*written=1; }
    double t=times[0],arrival=times[0]+tau;
    for (size_t row=1;row<samples && st==MF_OK;++row) {
        while (t<times[row]) {
            double end=fmin(times[row],t+max_step);
            if (t<arrival && arrival<end) end=arrival;
            double h=end-t;
            if (!isfinite(h) || h<=0 || t+h<=t) { st=MF_ERR_DOMAIN;break; }
            c.segment=t;
            st=mf_vmar_step(ctx,method,t,h,x,n,work,work_n,next);
            if (st!=MF_OK) break;
            c.segment=end;
            double val=0;
            st=source_value(m,&c,source,end,next,n,u,v,&val);
            if (st==MF_OK) st=mf_pipeline_append(c.history,end,val);
            if (st!=MF_OK) break;
            memcpy(x,next,n*sizeof(double));t=end;c.last=t;
        }
        if (st==MF_OK) { memcpy(out+row*n,x,n*sizeof(double));++*written; }
    }
    mf_pipeline_destroy(c.history);mf_vmar_context_destroy(ctx);
    free(work);free(x);free(next);free(u);free(v);return st;
}
