#include "vmar_modelfstc/model.h"
#include <assert.h>
#include <math.h>
#include <string.h>

static void add(mf_model *m,const char *id,mf_kind kind)
{
    mf_entity_spec s={id,id,"u","prueba",kind};
    assert(mf_add_entity(m,&s)==MF_OK);
}
int main(void)
{
    mf_model *m=NULL;
    mf_compiled *c=NULL;
    assert(mf_model_create("expresiones",&m)==MF_OK);
    add(m,"X",MF_STOCK); add(m,"K",MF_CONSTANT); add(m,"Q",MF_FLOW);
    add(m,"B",MF_AUX); add(m,"A",MF_AUX); add(m,"U",MF_INPUT);
    assert(mf_set_initial(m,"X",3)==MF_OK);
    assert(mf_set_initial(m,"K",2)==MF_OK);
    mf_flow_spec flow={"Q",NULL,"X",0};
    assert(mf_bind_flow(m,&flow)==MF_OK);
    assert(mf_set_expression(m,"Q","max(0, B - U)")==MF_OK);
    assert(mf_set_expression(m,"B","2 * A")==MF_OK);
    assert(mf_set_expression(m,"A","X + K")==MF_OK);
    assert(mf_validate(m)==MF_OK && mf_compile(m,&c)==MF_OK);
    size_t n=0,idx[3]={0};
    assert(mf_dependencies(c,"Q",NULL,0,&n)==MF_OK && n==2);
    assert(mf_dependencies(c,"Q",idx,3,&n)==MF_OK && idx[0]==3 && idx[1]==5);
    double values[6]={3,999,0,0,0,1}, out[6]={0};
    assert(mf_evaluate(c,values,6,out,6)==MF_OK);
    assert(out[0]==3 && out[1]==2 && out[2]==9 && out[3]==10 && out[4]==5);
    values[5]=NAN; out[0]=123;
    assert(mf_evaluate(c,values,6,out,6)==MF_ERR_DOMAIN && out[0]==123);
    mf_compiled_destroy(c);
    assert(mf_set_expression(m,"A","B")==MF_OK);
    assert(mf_validate(m)==MF_ERR_CYCLE);
    assert(mf_set_expression(m,"A","missing")==MF_OK);
    assert(mf_validate(m)==MF_ERR_REFERENCE);
    assert(mf_set_expression(m,"A","min(1,)")==MF_OK);
    assert(mf_validate(m)==MF_ERR_EXPRESSION);
    assert(mf_set_expression(m,"A","1e+")==MF_OK);
    assert(mf_validate(m)==MF_ERR_EXPRESSION);
    assert(mf_set_expression(m,"A","1 / (U - U)")==MF_OK);
    assert(mf_compile(m,&c)==MF_OK);
    values[5]=1; out[0]=123;
    assert(mf_evaluate(c,values,6,out,6)==MF_ERR_DOMAIN && out[0]==123);
    mf_compiled_destroy(c);
    assert(mf_set_expression(m,"A","min(3.5e1, 40) / 7 - -1")==MF_OK);
    assert(mf_compile(m,&c)==MF_OK && mf_evaluate(c,values,6,out,6)==MF_OK);
    assert(out[4]==6);
    mf_model_destroy(m); mf_compiled_destroy(c);
    return 0;
}
