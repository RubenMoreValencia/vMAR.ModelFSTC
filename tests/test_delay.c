#include "vmar_modelfstc/delay.h"
#include <assert.h>
#include <math.h>

static void field(const mf_compiled *c,const double *x,const double *u,double *dx,size_t n)
{
    assert(mf_dynamic_field(c,x,n,u,4,dx,n)==MF_OK);
}
/* Integrador independiente, exclusivo del oráculo de prueba. */
static void check_response(size_t stages)
{
    mf_model *m=NULL; mf_compiled *c=NULL;
    mf_entity_spec v={"V","Volumen","u","test",MF_STOCK};
    mf_entity_spec d={"D","Demora","u/d","test",MF_DELAY};
    mf_entity_spec u={"U","Entrada","u/d","test",MF_INPUT};
    mf_entity_spec q={"Q","Caudal","u/d","test",MF_FLOW};
    mf_flow_spec f={"Q",NULL,"V",0};
    assert(mf_model_create("retardo",&m)==MF_OK);
    assert(mf_add_entity(m,&v)==MF_OK && mf_add_entity(m,&d)==MF_OK);
    assert(mf_add_entity(m,&u)==MF_OK && mf_add_entity(m,&q)==MF_OK);
    assert(mf_set_initial(m,"V",0)==MF_OK && mf_bind_flow(m,&f)==MF_OK);
    assert(mf_set_expression(m,"Q","D")==MF_OK);
    assert(mf_configure_delay(m,"D","U",0,stages,0)==MF_ERR_ARGUMENT);
    assert(mf_configure_delay(m,"D","missing",2,stages,0)==MF_OK);
    assert(mf_validate(m)==MF_ERR_REFERENCE);
    assert(mf_configure_delay(m,"D","U",2,stages,0)==MF_OK);
    assert(mf_compile(m,&c)==MF_OK);
    size_t ns=0,ne=0;
    assert(mf_dynamic_shape(c,&ns,&ne)==MF_OK && ns==stages+1 && ne==4);
    double x[3]={0}, input[4]={0,0,1,0};
    assert(mf_dynamic_initial(c,x,3)==MF_OK);
    double dt=0.005,k1[3],k2[3],k3[3],k4[3],tmp[3];
    for (size_t step=0;step<1000;++step) {
        field(c,x,input,k1,ns);
        for (size_t j=0;j<ns;++j) tmp[j]=x[j]+dt*k1[j]/2;
        field(c,tmp,input,k2,ns);
        for (size_t j=0;j<ns;++j) tmp[j]=x[j]+dt*k2[j]/2;
        field(c,tmp,input,k3,ns);
        for (size_t j=0;j<ns;++j) tmp[j]=x[j]+dt*k3[j];
        field(c,tmp,input,k4,ns);
        for (size_t j=0;j<ns;++j) x[j]+=dt*(k1[j]+2*k2[j]+2*k3[j]+k4[j])/6;
    }
    double expected=stages==1 ? 1-exp(-5.0/2) : 1-6*exp(-5.0);
    double volume=stages==1 ? 5-2*(1-exp(-5.0/2)) : 5-2+7*exp(-5.0);
    assert(fabs(x[ns-1]-expected)<1e-8 && fabs(x[0]-volume)<1e-8);
    double dx[3]={42,42,42}; input[2]=NAN;
    assert(mf_dynamic_field(c,x,ns,input,ne,dx,ns)==MF_ERR_DOMAIN && dx[0]==42);
    mf_model_destroy(m); mf_compiled_destroy(c);
}
int main(void) { check_response(1); check_response(2); return 0; }
