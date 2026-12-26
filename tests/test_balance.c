#include "vmar_modelfstc/model.h"
#include <assert.h>
#include <float.h>
#include <math.h>
#include <string.h>

int main(void)
{
    mf_model *m=NULL;
    mf_compiled *c=NULL;
    mf_entity_spec a={"A","Deposito A","m3","prueba",MF_STOCK};
    mf_entity_spec b={"B","Deposito B","L","prueba",MF_STOCK};
    mf_entity_spec q={"Q","Transferencia","m3/d","prueba",MF_FLOW};
    mf_entity_spec in={"I","Entrada","m3/d","prueba",MF_FLOW};
    mf_entity_spec out={"O","Salida","L/d","prueba",MF_FLOW};
    mf_flow_spec fq={"Q","A","B",0}, fi={"I",NULL,"A",0}, fo={"O","B",NULL,0};
    assert(mf_model_create("balance",&m)==MF_OK);
    assert(mf_add_entity(m,&a)==MF_OK && mf_add_entity(m,&b)==MF_OK);
    assert(mf_add_entity(m,&q)==MF_OK && mf_add_entity(m,&in)==MF_OK);
    assert(mf_add_entity(m,&out)==MF_OK);
    assert(mf_set_initial(m,"A",10)==MF_OK && mf_set_initial(m,"B",1000)==MF_OK);
    assert(mf_set_expression(m,"Q","1")==MF_OK);
    assert(mf_set_expression(m,"I","1")==MF_OK && mf_set_expression(m,"O","1")==MF_OK);
    assert(mf_bind_flow_scaled(m,&fq,1,NAN)==MF_ERR_ARGUMENT);
    assert(mf_bind_flow_scaled(m,&fq,1,1000)==MF_OK);
    assert(mf_bind_flow(m,&fi)==MF_OK && mf_bind_flow(m,&fo)==MF_OK);
    assert(mf_compile(m,&c)==MF_OK);
    mf_model_destroy(m);
    size_t ns=0,nf=0;
    assert(mf_balance_shape(c,&ns,&nf)==MF_OK && ns==2 && nf==3);
    assert(strcmp(mf_balance_stock_id(c,1),"B")==0);
    assert(strcmp(mf_balance_flow_id(c,0),"Q")==0);
    assert(mf_balance_stock_id(c,2)==NULL);
    double mat[6]={9,9,9,9,9,9};
    assert(mf_balance_incidence(c,mat,5)==MF_ERR_ARGUMENT && mat[0]==9);
    assert(mf_balance_incidence(c,mat,6)==MF_OK);
    assert(mat[0]==-1 && mat[1]==1 && mat[2]==0);
    assert(mat[3]==1000 && mat[4]==0 && mat[5]==-1);
    double rates[3]={2,3,500}, dx[2]={42,42};
    assert(mf_balance_evaluate(c,rates,3,dx,2)==MF_OK);
    assert(dx[0]==1 && dx[1]==1500);
    /* Balance expresado en m3/d: 1 + 1500/1000 = 3 - 500/1000. */
    assert(fabs(dx[0]+dx[1]/1000-(rates[1]-rates[2]/1000))<1e-12);
    rates[0]=-1; dx[0]=42; dx[1]=42;
    assert(mf_balance_evaluate(c,rates,3,dx,2)==MF_ERR_DOMAIN && dx[0]==42 && dx[1]==42);
    rates[0]=INFINITY;
    assert(mf_balance_evaluate(c,rates,3,dx,2)==MF_ERR_DOMAIN && dx[0]==42);
    rates[0]=DBL_MAX;
    assert(mf_balance_evaluate(c,rates,3,dx,2)==MF_ERR_DOMAIN && dx[0]==42);
    assert(mf_balance_evaluate(c,rates,2,dx,2)==MF_ERR_ARGUMENT);
    mf_compiled_destroy(c);
    m=NULL; c=NULL;
    assert(mf_model_create("signed",&m)==MF_OK);
    assert(mf_add_entity(m,&a)==MF_OK && mf_set_initial(m,"A",0)==MF_OK);
    assert(mf_add_entity(m,&q)==MF_OK && mf_set_expression(m,"Q","1")==MF_OK);
    mf_flow_spec signed_q={"Q",NULL,"A",1};
    assert(mf_bind_flow(m,&signed_q)==MF_OK && mf_compile(m,&c)==MF_OK);
    double negative=-2, signed_dx=0;
    assert(mf_balance_evaluate(c,&negative,1,&signed_dx,1)==MF_OK && signed_dx==-2);
    mf_model_destroy(m); mf_compiled_destroy(c);
    return 0;
}
