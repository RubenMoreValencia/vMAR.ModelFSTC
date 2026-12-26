#include "vmar_modelfstc/import.h"
#include "vmar_modelfstc/export.h"
#include "vmar_modelfstc/delay.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static mf_status read_text(const char *s,mf_model **m)
{
    FILE *f=tmpfile(); assert(f);
    assert(fputs(s,f)>=0); rewind(f);
    mf_status status=mf_import_json(f,m); fclose(f); return status;
}
static char *contents(FILE *f)
{
    assert(fflush(f)==0); assert(fseek(f,0,SEEK_END)==0);
    long n=ftell(f); assert(n>=0); rewind(f);
    char *s=malloc((size_t)n+1); assert(s);
    assert(fread(s,1,(size_t)n,f)==(size_t)n); s[n]=0; return s;
}
int main(void)
{
    mf_model *m=NULL,*loaded=NULL;
    mf_compiled *a=NULL,*b=NULL;
    mf_entity_spec e[]={
        {"V","Volumen \"A\"","m3","fuente",MF_STOCK},
        {"Q","Salida","m3/d","fuente",MF_FLOW},
        {"K","Coeficiente","1/d",NULL,MF_CONSTANT},
        {"D","Retardo","m3/d",NULL,MF_DELAY}
    };
    assert(mf_model_create("Reservorio",&m)==MF_OK);
    for (size_t i=0;i<4;++i) assert(mf_add_entity(m,&e[i])==MF_OK);
    assert(mf_set_initial(m,"V",10)==MF_OK);
    assert(mf_set_initial(m,"K",0.2)==MF_OK);
    assert(mf_set_expression(m,"Q","K * V")==MF_OK);
    mf_flow_spec flow={"Q","V",NULL,0};
    assert(mf_bind_flow_scaled(m,&flow,2,1)==MF_OK);
    assert(mf_configure_delay(m,"D","Q",3,2,1)==MF_OK);
    mf_causal_spec h={"V","D",MF_SIGN_POSITIVE,"rango","hipotesis"};
    assert(mf_add_causal_hypothesis(m,&h)==MF_OK);
    assert(mf_compile(m,&a)==MF_OK);
    FILE *f=tmpfile(),*g=tmpfile(); assert(f && g);
    assert(mf_export_json(a,NULL,f)==MF_OK); rewind(f);
    assert(mf_import_json(f,&loaded)==MF_OK);
    assert(mf_compile(loaded,&b)==MF_OK);
    assert(mf_export_json(b,NULL,g)==MF_OK);
    char *x=contents(f),*y=contents(g);
    assert(!strcmp(x,y)); free(x); free(y);
    fclose(f); fclose(g);
    mf_compiled_destroy(a); mf_compiled_destroy(b);
    mf_model_destroy(m); mf_model_destroy(loaded);
    const char *bad[]={"", "{}", "[]", "{\"schema\":1,\"schema\":2}",
        "{\"schema\":\"wrong\"}", "{\"a\":01}", "{\"a\":\"\\u0000\"}",
        "{\"a\":\"\\ud800\"}", "{} trailing"};
    for (size_t i=0;i<sizeof(bad)/sizeof(bad[0]);++i) {
        loaded=NULL; assert(read_text(bad[i],&loaded)!=MF_OK && !loaded);
    }
    const char *legacy="{\"schema\":\"vmar.modelfstc.exchange/0.1\",\"name\":\"X\","
        "\"entities\":[{\"id\":\"V\",\"label\":null,\"unit\":\"m3\",\"source\":null,"
        "\"kind\":\"stock\",\"expression\":null,\"initial\":1}],\"causal_edges\":null}";
    assert(read_text(legacy,&loaded)==MF_OK); mf_model_destroy(loaded);
    return 0;
}
