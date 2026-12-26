#include "vmar_modelfstc/events.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

mf_status mf_events_integrate(const mf_compiled *m,mf_event_step_fn step,void *user,
    const double *times,size_t samples,const double *initial,size_t n,
    const mf_event *events,size_t ne,double *out,size_t cap,size_t *written)
{
    if (written) *written=0;
    size_t ns=0,entities=0,stocks=0,flows=0;
    if (!m || !step || !times || !samples || !initial || !out || !written ||
        (ne && !events) || mf_dynamic_shape(m,&ns,&entities)!=MF_OK ||
        mf_balance_shape(m,&stocks,&flows)!=MF_OK || n!=ns || !n ||
        samples>SIZE_MAX/n || samples*n>SIZE_MAX/sizeof(double) || cap<samples*n ||
        entities>SIZE_MAX/sizeof(double) || ne>SIZE_MAX/sizeof(size_t))
        return MF_ERR_ARGUMENT;
    for (size_t i=0;i<samples;++i)
        if (!isfinite(times[i]) || (i && times[i]<=times[i-1])) return MF_ERR_ARGUMENT;
    for (size_t i=0;i<n;++i) if (!isfinite(initial[i])) return MF_ERR_DOMAIN;
    size_t *indices=ne?malloc(ne*sizeof(*indices)):NULL;
    if (ne && !indices) return MF_ERR_MEMORY;
    mf_status status=MF_OK;
    for (size_t j=0;j<ne;++j) {
        const mf_event *e=&events[j];
        if (!e->id || !isfinite(e->time) || !isfinite(e->value) ||
            e->time<times[0] || e->time>times[samples-1] ||
            (j && e->time<events[j-1].time) ||
            e->kind<MF_EVENT_STOCK_SET || e->kind>MF_EVENT_INPUT_SET) {
            status=MF_ERR_ARGUMENT; break;
        }
        size_t i=0;
        if (e->kind==MF_EVENT_INPUT_SET) {
            for (;i<entities;++i) {
                const mf_entity_spec *s=mf_compiled_entity_at(m,i);
                if (s->kind==MF_INPUT && !strcmp(s->id,e->id)) break;
            }
            if (i==entities) { status=MF_ERR_REFERENCE; break; }
        } else {
            for (;i<stocks;++i) if (!strcmp(mf_balance_stock_id(m,i),e->id)) break;
            if (i==stocks) { status=MF_ERR_REFERENCE; break; }
        }
        indices[j]=i;
    }
    if (status!=MF_OK) { free(indices); return status; }
    double *x=malloc(n*sizeof(*x)),*next=malloc(n*sizeof(*next));
    double *values=calloc(entities,sizeof(*values));
    unsigned char *active=calloc(entities,sizeof(*active));
    if (!x || !next || !values || !active) {
        free(indices);free(x);free(next);free(values);free(active);return MF_ERR_MEMORY;
    }
    memcpy(x,initial,n*sizeof(*x));
    double t=times[0]; size_t j=0;
    for (size_t row=0;row<samples && status==MF_OK;++row) {
        double target=times[row];
        for (;;) {
            /* Aplicar todos los eventos en el instante actual antes de publicar. */
            while (j<ne && events[j].time==t) {
                size_t i=indices[j]; double v=events[j].value;
                if (events[j].kind==MF_EVENT_INPUT_SET) { values[i]=v;active[i]=1; }
                else if (events[j].kind==MF_EVENT_STOCK_SET) x[i]=v;
                else { x[i]+=v; if (!isfinite(x[i])) { status=MF_ERR_DOMAIN;break; } }
                ++j;
            }
            if (status!=MF_OK || t==target) break;
            double end=target;
            if (j<ne && events[j].time<end) end=events[j].time;
            double h=end-t;
            if (!isfinite(h) || h<=0 || t+h<=t) { status=MF_ERR_DOMAIN;break; }
            status=step(t,h,x,n,values,active,entities,next,user);
            if (status!=MF_OK) break;
            for (size_t i=0;i<n;++i) if (!isfinite(next[i])) { status=MF_ERR_DOMAIN;break; }
            if (status!=MF_OK) break;
            memcpy(x,next,n*sizeof(*x));t=end;
        }
        if (status==MF_OK) { memcpy(out+row*n,x,n*sizeof(*x));++*written; }
    }
    free(indices);free(x);free(next);free(values);free(active);
    return status;
}
