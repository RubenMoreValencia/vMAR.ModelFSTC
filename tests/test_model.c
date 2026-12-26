#include "vmar_modelfstc/model.h"
#include <assert.h>
#include <math.h>
#include <string.h>

int main(void)
{
    mf_model *m=NULL;
    mf_compiled *compiled=NULL;
    mf_entity_spec stock={"V","Volumen","m3","caso",MF_STOCK};
    mf_entity_spec flow={"Q","Entrada","m3/d","caso",MF_FLOW};
    mf_entity_spec aux={"A","Auxiliar","m3/d","caso",MF_AUX};
    mf_flow_spec binding={"Q",NULL,"V",0};
    mf_causal_spec link={"A","Q",MF_SIGN_POSITIVE,"dominio declarado","hipotesis"};
    assert(mf_model_create("reservorio",&m)==MF_OK);
    assert(mf_add_entity(m,&stock)==MF_OK);
    assert(mf_add_entity(m,&stock)==MF_ERR_DUPLICATE);
    assert(mf_diagnostic_count(m)==1);
    assert(mf_diagnostic_at(m,0)->status==MF_ERR_DUPLICATE);
    assert(mf_add_entity(m,&flow)==MF_OK);
    assert(mf_add_entity(m,&aux)==MF_OK);
    assert(mf_validate(m)!=MF_OK);
    assert(mf_set_initial(m,"V",NAN)==MF_ERR_ARGUMENT);
    assert(mf_set_initial(m,"V",10)==MF_OK);
    mf_flow_spec bad={"Q","inexistente","V",0};
    assert(mf_bind_flow(m,&bad)==MF_ERR_REFERENCE);
    assert(mf_bind_flow(m,&binding)==MF_OK);
    assert(mf_set_expression(m,"Q","A")==MF_OK);
    assert(mf_set_expression(m,"A","1")==MF_OK);
    assert(mf_add_causal_hypothesis(m,&link)==MF_OK);
    assert(mf_validate(m)==MF_OK);
    assert(mf_compile(m,&compiled)==MF_OK && compiled);
    mf_model_destroy(m);
    assert(mf_compiled_entity_count(compiled)==3);
    assert(strcmp(mf_compiled_entity_at(compiled,0)->id,"V")==0);
    assert(mf_compiled_entity_at(compiled,3)==NULL);
    mf_compiled_destroy(compiled);
    mf_model_destroy(NULL);
    return 0;
}
