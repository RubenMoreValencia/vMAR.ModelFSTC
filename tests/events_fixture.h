#include "vmar_modelfstc/events.h"
#include <assert.h>
static mf_compiled *event_model(void)
{
    mf_model *m=NULL; mf_compiled *c=NULL;
    mf_entity_spec x={"X","Nivel","kg",NULL,MF_STOCK};
    mf_entity_spec u={"U","Entrada","kg/d",NULL,MF_INPUT};
    mf_entity_spec q={"Q","Flujo","kg/d",NULL,MF_FLOW};
    mf_flow_spec f={"Q",NULL,"X",0};
    assert(mf_model_create("Eventos",&m)==MF_OK);
    assert(mf_add_entity(m,&x)==MF_OK);
    assert(mf_add_entity(m,&u)==MF_OK);
    assert(mf_add_entity(m,&q)==MF_OK);
    assert(mf_set_initial(m,"X",0)==MF_OK);
    assert(mf_set_expression(m,"Q","U")==MF_OK);
    assert(mf_bind_flow(m,&f)==MF_OK);
    assert(mf_compile(m,&c)==MF_OK);
    mf_model_destroy(m); return c;
}
