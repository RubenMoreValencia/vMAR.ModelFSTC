#include "vmar_modelfstc/session.h"
#include "vmar_modelfstc/vmar_adapter.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
typedef struct { size_t index,count; } input_spec;
static mf_status forcing(double t,double *v,size_t n,void *user)
{
    (void)t;input_spec *s=user;
    if (n!=s->count) return MF_ERR_ARGUMENT;
    v[s->index]=100;return MF_OK;
}
int main(int argc,char **argv)
{
    assert(argc==2);
    mf_session *s=NULL;assert(mf_session_open(argv[1],&s)==MF_OK);
    size_t n=0,e=0,u=0;assert(mf_session_shape(s,&n,&e)==MF_OK && n==5);
    assert(mf_session_entity_index(s,"U",&u)==MF_OK);
    input_spec input={u,e};mf_vmar_context *ctx=NULL;
    assert(mf_vmar_context_create(mf_session_compiled(s),forcing,&input,&ctx)==MF_OK);
    double x[5],traj[501*5];size_t rows=0;
    assert(mf_session_initial(s,x,5)==MF_OK);
    assert(mf_vmar_integrate(ctx,VMAR_RK4,0,0.01,500,x,n,traj,501*5,&rows)==MF_OK);
    assert(rows==501);
    /* Cascada lineal de cinco etapas con salida y merma proporcional. */
    double r=0.82,k=0.8,t=5,term=1,series=1;
    for (size_t i=0;i<5;++i) {
        if (i) { term*=r*t/(double)i;series+=term; }
        double exact=100*pow(k,(double)i)/pow(r,(double)(i+1))*(1-exp(-r*t)*series);
        assert(fabs(traj[500*5+i]-exact)<1e-8);
    }
    mf_vmar_context_destroy(ctx);mf_session_close(s);return 0;
}
