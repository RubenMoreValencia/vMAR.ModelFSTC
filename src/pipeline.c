#include "vmar_modelfstc/pipeline.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
struct mf_pipeline_history {
    double past;
    double *times,*values;
    size_t count,capacity;
};
mf_status mf_pipeline_create(double t0,double initial,double past,mf_pipeline_history **out)
{
    if (!out) return MF_ERR_ARGUMENT;
    *out=NULL;
    if (!isfinite(t0) || !isfinite(initial) || !isfinite(past)) return MF_ERR_DOMAIN;
    mf_pipeline_history *h=calloc(1,sizeof(*h));
    if (!h) return MF_ERR_MEMORY;
    h->past=past;
    mf_status st=mf_pipeline_append(h,t0,initial);
    if (st!=MF_OK) { mf_pipeline_destroy(h);return st; }
    *out=h;return MF_OK;
}
void mf_pipeline_destroy(mf_pipeline_history *h)
{ if (h) { free(h->times);free(h->values);free(h); } }
mf_status mf_pipeline_append(mf_pipeline_history *h,double t,double v)
{
    if (!h) return MF_ERR_ARGUMENT;
    if (!isfinite(t) || !isfinite(v)) return MF_ERR_DOMAIN;
    if (h->count && t<=h->times[h->count-1]) return MF_ERR_ARGUMENT;
    if (h->count==h->capacity) {
        size_t cap=h->capacity ? h->capacity*2 : 16;
        if (cap<h->capacity || cap>SIZE_MAX/sizeof(double)) return MF_ERR_MEMORY;
        double *times=malloc(cap*sizeof(*times)), *values=malloc(cap*sizeof(*values));
        if (!times || !values) { free(times);free(values);return MF_ERR_MEMORY; }
        for (size_t i=0;i<h->count;++i) { times[i]=h->times[i];values[i]=h->values[i]; }
        free(h->times);free(h->values);
        h->times=times;h->values=values;h->capacity=cap;
    }
    h->times[h->count]=t;h->values[h->count]=v;++h->count;
    return MF_OK;
}
mf_status mf_pipeline_value(const mf_pipeline_history *h,double t,double *out)
{
    if (!h || !h->count || !out) return MF_ERR_ARGUMENT;
    if (!isfinite(t)) return MF_ERR_DOMAIN;
    if (t<h->times[0]) { *out=h->past;return MF_OK; }
    if (t>h->times[h->count-1]) return MF_ERR_REFERENCE;
    size_t lo=0,hi=h->count-1;
    while (hi-lo>1) {
        size_t mid=lo+(hi-lo)/2;
        if (h->times[mid]<=t) lo=mid;else hi=mid;
    }
    if (t==h->times[hi]) { *out=h->values[hi];return MF_OK; }
    if (t==h->times[lo]) { *out=h->values[lo];return MF_OK; }
    double span=h->times[hi]-h->times[lo];
    if (!isfinite(span) || span<=0) return MF_ERR_DOMAIN;
    double a=(t-h->times[lo])/span;
    double v=(1-a)*h->values[lo]+a*h->values[hi];
    if (!isfinite(v)) return MF_ERR_DOMAIN;
    *out=v;return MF_OK;
}
