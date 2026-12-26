#include "vmar_modelfstc/model.h"
#include "vmar_modelfstc/delay.h"
#include "vmar_modelfstc/import.h"
#include "vmar_modelfstc/session.h"
#include "vmar_modelfstc/visual.h"
#include "vmar_modelfstc/xmile.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static mf_model *formula(const char *s)
{
    mf_model *m=NULL;
    mf_entity_spec x={"X","X","1",NULL,MF_STOCK}, a={"A","Auxiliar","1",NULL,MF_AUX};
    assert(mf_model_create("Funciones",&m)==MF_OK);
    assert(mf_add_entity(m,&x)==MF_OK && mf_add_entity(m,&a)==MF_OK);
    assert(mf_set_initial(m,"X",4)==MF_OK && mf_set_expression(m,"A",s)==MF_OK);
    return m;
}
static void evaluate(const char *s,mf_status expected,double answer)
{
    mf_model *m=formula(s); mf_compiled *c=NULL;
    assert(mf_compile(m,&c)==MF_OK);
    double x[2]={4,0}, y[2]={-77,-77};
    assert(mf_evaluate(c,x,2,y,2)==expected);
    if (expected==MF_OK) assert(fabs(y[1]-answer)<1e-10);
    else assert(y[0]==-77 && y[1]==-77);
    mf_compiled_destroy(c); mf_model_destroy(m);
}
static void diagnostics(void)
{
    FILE *f=tmpfile(); assert(f);
    fputs("{\n  \"schema\":",f); rewind(f);
    mf_model *m=NULL; mf_error_info e;
    assert(mf_import_json_ex(f,&m,&e)!=MF_OK && !m);
    assert(e.line>0 && e.column>0 && !strcmp(e.field,"json")); fclose(f);
    f=tmpfile(); assert(f);
    fputs("{\"schema\":\"vmar.modelfstc.exchange/0.1\",\"name\":\"X\","
          "\"entities\":[{\"id\":\"A\",\"label\":\"A\",\"unit\":\"1\",\"source\":null,"
          "\"kind\":\"aux\",\"expression\":null,\"initial\":null}],\"causal_edges\":null}",f);
    rewind(f);
    assert(mf_import_json_ex(f,&m,&e)==MF_ERR_EXPRESSION && !m);
    assert(!strcmp(e.entity_id,"A") && e.status==MF_ERR_EXPRESSION); fclose(f);
    m=formula("no_existe(X)");
    assert(mf_validate(m)==MF_ERR_EXPRESSION);
    const mf_diagnostic *d=mf_diagnostic_at(m,0);
    assert(d && d->entity_id && !strcmp(d->entity_id,"A"));
    mf_model_destroy(m);
}
static void visual(const char *path)
{
    mf_session *s=NULL; assert(mf_session_open(path,&s)==MF_OK);
    size_t n=0; assert(mf_session_entity_index(s,"Circ",&n)==MF_OK && n==4);
    assert(mf_session_entity_index(s,"missing",&n)==MF_ERR_REFERENCE);
    const mf_compiled *c=mf_session_compiled(s);
    size_t ns=0,ne=0; assert(mf_session_shape(s,&ns,&ne)==MF_OK && ns==5);
    double *state=calloc(ns,sizeof(double)), *u=calloc(ne,sizeof(double));
    double *v=calloc(ne,sizeof(double)); assert(state && u && v);
    assert(mf_session_initial(s,state,ns)==MF_OK);
    assert(mf_dynamic_values(c,state,ns,u,ne,v,ne)==MF_OK);
    mf_causal_graph *g=NULL;
    assert(mf_causal_graph_create(c,v,ne,1e-5,1e-8,&g)==MF_OK);
    int negative=0;
    for (size_t i=0;i<mf_causal_edge_count(g);++i) {
        const mf_edge *e=mf_causal_edge_at(g,i);
        if (e->source==4 && e->target==11 && e->sign==MF_SIGN_NEGATIVE) negative=1;
    }
    assert(negative);
    for (int format=0;format<2;++format) {
        FILE *f=tmpfile(); assert(f);
        assert(mf_visual_forrester(c,(mf_visual_format)format,NULL,v,ne,f)==MF_OK);
        assert(ftell(f)>100); fclose(f);
        f=tmpfile(); assert(f);
        assert(mf_visual_causal(c,g,(mf_visual_format)format,NULL,v,ne,f)==MF_OK);
        fclose(f);
    }
    FILE *xml=tmpfile(); assert(xml);
    int loss=0;
    assert(mf_export_xmile(c,xml,&loss)==MF_OK);
    rewind(xml);
    mf_model *restored=NULL; mf_compiled *copy=NULL;
    assert(mf_import_xmile(xml,&restored)==MF_OK); fclose(xml);
    assert(mf_compile(restored,&copy)==MF_OK);
    double a[5],b[5];
    assert(mf_dynamic_field(c,state,ns,u,ne,a,5)==MF_OK);
    assert(mf_dynamic_field(copy,state,ns,u,ne,b,5)==MF_OK);
    for (size_t i=0;i<5;++i) assert(fabs(a[i]-b[i])<1e-10);
    mf_compiled_destroy(copy); mf_model_destroy(restored);
    mf_causal_graph_destroy(g); free(state); free(u); free(v); mf_session_close(s);
}
int main(int argc,char **argv)
{
    assert(argc==2);
    evaluate("pow(X,0.5)+sqrt(X)+log(exp(1))",MF_OK,5);
    evaluate("pow(-2,3)",MF_OK,-8);
    evaluate("pow(-2,0.5)",MF_ERR_DOMAIN,0);
    evaluate("pow(0,0)",MF_ERR_DOMAIN,0);
    evaluate("log(0)",MF_ERR_DOMAIN,0);
    evaluate("sqrt(-1)",MF_ERR_DOMAIN,0);
    evaluate("exp(10000)",MF_ERR_DOMAIN,0);
    diagnostics(); visual(argv[1]); return 0;
}
