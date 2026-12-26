#include "vmar_modelfstc/vmar_adapter.h"
#include <assert.h>
#include <math.h>

static mf_status external(double t,double *values,size_t count,void *user)
{
    if (count!=3) return MF_ERR_ARGUMENT;
    if (user && t>0.5) return MF_ERR_DOMAIN;
    values[1]=t;
    return MF_OK;
}
int main(void)
{
    mf_model *m=NULL; mf_compiled *c=NULL; mf_vmar_context *ctx=NULL;
    mf_entity_spec x={"X","Estado","u","test",MF_STOCK};
    mf_entity_spec u={"U","Entrada","u/d","test",MF_INPUT};
    mf_entity_spec q={"Q","Salida","u/d","test",MF_FLOW};
    mf_flow_spec flow={"Q","X",NULL,1};
    assert(mf_model_create("vmar",&m)==MF_OK);
    assert(mf_add_entity(m,&x)==MF_OK && mf_add_entity(m,&u)==MF_OK);
    assert(mf_add_entity(m,&q)==MF_OK);
    assert(mf_set_initial(m,"X",0)==MF_OK);
    assert(mf_bind_flow(m,&flow)==MF_OK);
    /* dX/dt = t-X, con entrada U(t)=t. Flujo firmado. */
    assert(mf_set_expression(m,"Q","X-U")==MF_OK);
    assert(mf_compile(m,&c)==MF_OK);
    assert(mf_vmar_context_create(c,NULL,NULL,&ctx)==MF_ERR_ARGUMENT && !ctx);
    assert(mf_vmar_context_create(c,external,NULL,&ctx)==MF_OK);
    size_t required=0;
    assert(mf_vmar_workspace(VMAR_RK4,1,&required)==MF_OK && required>=5);
    double workspace[32], state=0, next=0;
    assert(required<=32);
    for (size_t i=0;i<10;++i) {
        assert(mf_vmar_step(ctx,VMAR_RK4,(double)i*0.1,0.1,&state,1,
                            workspace,32,&next)==MF_OK);
        state=next;
    }
    assert(fabs(state-exp(-1.0))<1e-6);
    double initial=2, proposal=42;
    assert(mf_vmar_step(ctx,VMAR_EULER,1,0.1,&initial,1,workspace,32,&proposal)==MF_OK);
    assert(fabs(proposal-1.9)<1e-12);
    proposal=42;
    assert(mf_vmar_step(ctx,VMAR_RK4,1,0.1,&initial,1,workspace,0,&proposal)!=MF_OK);
    assert(proposal==42);
    mf_vmar_context_destroy(ctx); ctx=NULL;
    assert(mf_vmar_context_create(c,external,m,&ctx)==MF_OK);
    next=42;
    assert(mf_vmar_step(ctx,VMAR_RK4,0.5,0.1,&state,1,workspace,32,&next)==MF_ERR_DOMAIN);
    assert(next==42);
    mf_vmar_context_destroy(ctx); mf_compiled_destroy(c); mf_model_destroy(m);
    return 0;
}
