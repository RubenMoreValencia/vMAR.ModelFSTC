#include "vmar_modelfstc/vmar_adapter.h"
#include <math.h>
#include <stdint.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct mf_vmar_context {
    const mf_compiled *compiled;
    mf_external_fn external;
    void *user;
    double *values;
    size_t entities, states;
    mf_status field_status;
    const double *overrides;
    const unsigned char *active;
};
static mf_status from_vmar(vmar_status s)
{
    switch (s) {
    case VMAR_OK: return MF_OK;
    case VMAR_ERR_NUMERIC: return MF_ERR_DOMAIN;
    case VMAR_ERR_FIELD: return MF_ERR_DOMAIN;
    case VMAR_ERR_WORKSPACE:
    case VMAR_ERR_DIMENSION:
    case VMAR_ERR_ARGUMENT: return MF_ERR_ARGUMENT;
    default: return MF_ERR_UNSUPPORTED;
    }
}
mf_status mf_vmar_context_create(const mf_compiled *compiled,mf_external_fn external,
                                 void *user,mf_vmar_context **out)
{
    if (!out) return MF_ERR_ARGUMENT;
    *out=NULL;
    size_t states=0,entities=0;
    if (mf_dynamic_shape(compiled,&states,&entities)!=MF_OK || !states || !entities ||
        entities>SIZE_MAX/sizeof(double)) return MF_ERR_ARGUMENT;
    for (size_t i=0;i<entities;++i) {
        const mf_entity_spec *e=mf_compiled_entity_at(compiled,i);
        if (e->kind==MF_INPUT && !external) return MF_ERR_ARGUMENT;
    }
    mf_vmar_context *ctx=calloc(1,sizeof(*ctx));
    if (!ctx) return MF_ERR_MEMORY;
    ctx->values=calloc(entities,sizeof(*ctx->values));
    if (!ctx->values) { free(ctx); return MF_ERR_MEMORY; }
    ctx->compiled=compiled; ctx->external=external; ctx->user=user;
    ctx->entities=entities; ctx->states=states; *out=ctx;
    return MF_OK;
}
void mf_vmar_context_destroy(mf_vmar_context *ctx)
{
    if (ctx) { free(ctx->values); free(ctx); }
}
vmar_status mf_vmar_field(double time,const double *state,size_t dimension,
                          double *derivative,void *context)
{
    mf_vmar_context *ctx=context;
    if (!ctx) return VMAR_ERR_ARGUMENT;
    ctx->field_status=MF_OK;
    if (!isfinite(time) || dimension!=ctx->states || !state || !derivative) {
        ctx->field_status=MF_ERR_ARGUMENT; return VMAR_ERR_FIELD;
    }
    memset(ctx->values,0,ctx->entities*sizeof(*ctx->values));
    if (ctx->external)
        ctx->field_status=ctx->external(time,ctx->values,ctx->entities,ctx->user);
    if (ctx->field_status==MF_OK && ctx->active)
        for (size_t i=0;i<ctx->entities;++i)
            if (ctx->active[i]) ctx->values[i]=ctx->overrides[i];
    if (ctx->field_status==MF_OK)
        ctx->field_status=mf_dynamic_field(ctx->compiled,state,dimension,
                                          ctx->values,ctx->entities,derivative,dimension);
    return ctx->field_status==MF_OK ? VMAR_OK : VMAR_ERR_FIELD;
}
mf_status mf_vmar_workspace(vmar_integrator method,size_t n,size_t *required)
{
    return from_vmar(vmar_workspace_required(method,n,required));
}
mf_status mf_vmar_step(mf_vmar_context *ctx,vmar_integrator method,double time,double step,
    const double *state,size_t dimension,double *workspace,size_t workspace_doubles,double *next)
{
    if (!ctx || dimension!=ctx->states) return MF_ERR_ARGUMENT;
    ctx->field_status=MF_OK;
    vmar_status s=vmar_step(method,time,step,mf_vmar_field,ctx,state,dimension,
                           workspace,workspace_doubles,next);
    return ctx->field_status!=MF_OK ? ctx->field_status : from_vmar(s);
}

mf_status mf_vmar_integrate(mf_vmar_context *ctx,vmar_integrator method,
    double t0,double step,size_t steps,const double *initial,size_t n,
    double *trajectory,size_t capacity,size_t *written)
{
    if (written) *written=0;
    if (!ctx || !initial || !trajectory || !written || n!=ctx->states ||
        !isfinite(t0) || !isfinite(step) || step<=0 || steps==SIZE_MAX ||
        !n || steps+1>SIZE_MAX/n || (steps+1)*n>SIZE_MAX/sizeof(double) || capacity<(steps+1)*n ||
        !isfinite(t0+step*(double)steps)) return MF_ERR_ARGUMENT;
    size_t need=0;
    mf_status st=mf_vmar_workspace(method,n,&need);
    if (st!=MF_OK || need>SIZE_MAX/sizeof(double) || n>SIZE_MAX/sizeof(double))
        return st==MF_OK?MF_ERR_MEMORY:st;
    double *work=malloc(need*sizeof(*work)), *next=malloc(n*sizeof(*next));
    if (!work || !next) { free(work); free(next); return MF_ERR_MEMORY; }
    for (size_t i=0;i<n;++i) if (!isfinite(initial[i])) {
        free(work); free(next); return MF_ERR_DOMAIN;
    }
    memcpy(trajectory,initial,n*sizeof(*initial)); *written=1;
    for (size_t j=0;j<steps;++j) {
        double t=t0+step*(double)j;
        if (!isfinite(t) || t+step<=t) { st=MF_ERR_DOMAIN; break; }
        st=mf_vmar_step(ctx,method,t,step,trajectory+j*n,n,work,need,next);
        if (st!=MF_OK) break;
        memcpy(trajectory+(j+1)*n,next,n*sizeof(*next)); ++*written;
    }
    free(work); free(next); return st;
}

typedef struct {
    mf_vmar_context *ctx;
    vmar_integrator method;
    double *work;
    size_t count;
} event_context;

static mf_status zero_external(double t,double *v,size_t n,void *user)
{
    (void)t;(void)v;(void)n;(void)user; return MF_OK;
}
static mf_status event_step(double t,double h,const double *x,size_t n,
    const double *v,const unsigned char *active,size_t entities,double *next,void *user)
{
    event_context *c=user;
    if (entities!=c->ctx->entities) return MF_ERR_ARGUMENT;
    c->ctx->overrides=v;c->ctx->active=active;
    mf_status st=mf_vmar_step(c->ctx,c->method,t,h,x,n,c->work,c->count,next);
    c->ctx->overrides=NULL;c->ctx->active=NULL;
    return st;
}
mf_status mf_vmar_integrate_events(const mf_compiled *model,vmar_integrator method,
    mf_external_fn external,void *user,const double *times,size_t samples,
    const double *initial,size_t states,const mf_event *events,size_t event_count,
    double *trajectory,size_t capacity,size_t *written)
{
    if (written) *written=0;
    mf_vmar_context *ctx=NULL;
    mf_status st=mf_vmar_context_create(model,external?external:zero_external,user,&ctx);
    if (st!=MF_OK) return st;
    size_t count=0;
    if (states!=ctx->states) st=MF_ERR_ARGUMENT;
    if (st==MF_OK) st=mf_vmar_workspace(method,states,&count);
    if (st==MF_OK && count>SIZE_MAX/sizeof(double)) st=MF_ERR_MEMORY;
    double *work=st==MF_OK?malloc(count*sizeof(*work)):NULL;
    if (st==MF_OK && !work) st=MF_ERR_MEMORY;
    if (st==MF_OK) {
        event_context c={ctx,method,work,count};
        st=mf_events_integrate(model,event_step,&c,times,samples,initial,states,
                              events,event_count,trajectory,capacity,written);
    }
    free(work);mf_vmar_context_destroy(ctx);return st;
}
