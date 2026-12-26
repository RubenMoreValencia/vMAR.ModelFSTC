#include "vmar_modelfstc/export.h"
#include "vmar_modelfstc/delay.h"
#include <assert.h>
#include <string.h>

static void contains(FILE *f,const char *needle)
{
    char buf[8192];
    rewind(f);
    size_t n=fread(buf,1,sizeof(buf)-1,f);
    buf[n]='\0';
    assert(strstr(buf,needle));
}
int main(void)
{
    mf_model *m=NULL; mf_compiled *c=NULL; mf_causal_graph *g=NULL;
    mf_entity_spec x={"X","Nivel \"A\"","u","test",MF_STOCK};
    mf_entity_spec q={"Q","Salida","u/d","test",MF_FLOW};
    mf_entity_spec d={"D","Demora","u/d","test",MF_DELAY};
    mf_flow_spec flow={"Q","X",NULL,0};
    assert(mf_model_create("modelo\nprueba",&m)==MF_OK);
    assert(mf_add_entity(m,&x)==MF_OK && mf_add_entity(m,&q)==MF_OK);
    assert(mf_add_entity(m,&d)==MF_OK && mf_set_initial(m,"X",2)==MF_OK);
    assert(mf_set_expression(m,"Q","X")==MF_OK && mf_bind_flow(m,&flow)==MF_OK);
    assert(mf_configure_delay(m,"D","Q",2,2,0)==MF_OK && mf_compile(m,&c)==MF_OK);
    double v[3]={2,0,0};
    assert(mf_causal_graph_create(c,v,3,1e-5,1e-7,&g)==MF_OK);
    int found=0;
    for (size_t i=0;i<mf_causal_edge_count(g);++i) {
        const mf_edge *e=mf_causal_edge_at(g,i);
        if (e->source==1 && e->target==2 && e->kind==MF_EDGE_DELAY) found=1;
    }
    assert(found);
    FILE *f=tmpfile(); assert(f);
    assert(mf_export_json(c,g,f)==MF_OK); contains(f,"\"schema\":\"vmar.modelfstc.exchange/0.1\"");
    contains(f,"Nivel \\\"A\\\""); contains(f,"\"stages\":2"); fclose(f);
    f=tmpfile(); assert(f); assert(mf_export_forrester_dot(c,f)==MF_OK);
    contains(f,"digraph forrester"); contains(f,"style=dashed"); fclose(f);
    f=tmpfile(); assert(f); assert(mf_export_forrester_mermaid(c,f)==MF_OK);
    contains(f,"flowchart LR"); contains(f,"-.->"); fclose(f);
    f=tmpfile(); assert(f); assert(mf_export_causal_dot(g,f)==MF_OK);
    contains(f,"delay"); fclose(f);
    f=tmpfile(); assert(f); assert(mf_export_causal_mermaid(g,f)==MF_OK);
    contains(f,"delay"); fclose(f);
    assert(mf_export_json(c,g,NULL)==MF_ERR_ARGUMENT);
    mf_causal_graph_destroy(g); mf_compiled_destroy(c); mf_model_destroy(m);
    return 0;
}
