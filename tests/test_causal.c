#include "vmar_modelfstc/causal.h"
#include <assert.h>
#include <math.h>
#include <string.h>

static int cycle(const size_t *nodes,size_t count,mf_sign sign,void *context)
{
    assert(nodes && count==2 && sign==MF_SIGN_NEGATIVE);
    ++*(int *)context;
    return 0;
}
static const mf_edge *edge(const mf_causal_graph *g,size_t a,size_t b,mf_edge_kind kind)
{
    for (size_t i=0;i<mf_causal_edge_count(g);++i) {
        const mf_edge *e=mf_causal_edge_at(g,i);
        if (e->source==a && e->target==b && e->kind==kind) return e;
    }
    return NULL;
}
int main(void)
{
    mf_model *m=NULL; mf_compiled *c=NULL; mf_causal_graph *g=NULL;
    mf_entity_spec x={"X","Nivel","u","prueba",MF_STOCK};
    mf_entity_spec k={"K","Constante","1","prueba",MF_CONSTANT};
    mf_entity_spec q={"Q","Salida","u/d","prueba",MF_FLOW};
    mf_entity_spec a={"A","Auxiliar","u","prueba",MF_AUX};
    mf_flow_spec f={"Q","X",NULL,0};
    mf_causal_spec hypothesis={"X","X",MF_SIGN_POSITIVE,"hipotesis","experto"};
    assert(mf_model_create("causal",&m)==MF_OK);
    assert(mf_add_entity(m,&x)==MF_OK && mf_add_entity(m,&k)==MF_OK);
    assert(mf_add_entity(m,&q)==MF_OK && mf_add_entity(m,&a)==MF_OK);
    assert(mf_set_initial(m,"X",2)==MF_OK && mf_set_initial(m,"K",1)==MF_OK);
    assert(mf_set_expression(m,"Q","K * X")==MF_OK);
    assert(mf_set_expression(m,"A","max(0, X - 2)")==MF_OK);
    assert(mf_bind_flow(m,&f)==MF_OK && mf_add_causal_hypothesis(m,&hypothesis)==MF_OK);
    assert(mf_compile(m,&c)==MF_OK);
    double v[4]={2,0,0,0};
    assert(mf_causal_graph_create(c,v,4,1e-5,1e-7,&g)==MF_OK);
    assert(mf_causal_node_count(g)==4 && strcmp(mf_causal_node_id(g,0),"X")==0);
    assert(edge(g,0,2,MF_EDGE_EXPRESSION)->sign==MF_SIGN_POSITIVE);
    assert(edge(g,2,0,MF_EDGE_BALANCE)->sign==MF_SIGN_NEGATIVE);
    assert(edge(g,0,3,MF_EDGE_EXPRESSION)->sign==MF_SIGN_CONDITIONAL);
    assert(edge(g,0,0,MF_EDGE_HYPOTHESIS)->sign==MF_SIGN_POSITIVE);
    size_t found=0; int truncated=0, visits=0;
    assert(mf_causal_cycles(g,4,10,100,cycle,&visits,&found,&truncated)==MF_OK);
    assert(found==1 && visits==1 && !truncated);
    assert(mf_causal_cycles(g,4,10,1,NULL,NULL,&found,&truncated)==MF_OK && truncated);
    mf_causal_graph_destroy(g); g=NULL;
    v[0]=4;
    assert(mf_causal_graph_create(c,v,4,1e-5,1e-7,&g)==MF_OK);
    assert(edge(g,0,3,MF_EDGE_EXPRESSION)->sign==MF_SIGN_POSITIVE);
    mf_causal_graph_destroy(g);
    assert(mf_causal_graph_create(c,v,4,0,1e-7,&g)==MF_ERR_ARGUMENT && !g);
    mf_model_destroy(m); mf_compiled_destroy(c);
    return 0;
}
