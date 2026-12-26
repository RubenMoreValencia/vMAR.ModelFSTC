#include "vmar_modelfstc/xmile.h"
#include "vmar_modelfstc/delay.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static mf_status read_xml(const char *s,mf_model **out)
{
    FILE *f=tmpfile(); assert(f);
    assert(fputs(s,f)>=0); rewind(f);
    mf_status status=mf_import_xmile(f,out); fclose(f); return status;
}
int main(void)
{
    mf_model *m=NULL,*n=NULL;
    mf_compiled *a=NULL,*b=NULL;
    mf_entity_spec specs[]={
        {"V","Volumen","m3","estudio",MF_STOCK},
        {"Q","Salida","m3/d",NULL,MF_FLOW},
        {"K","K","1/d",NULL,MF_CONSTANT},
        {"A","Auxiliar","m3/d",NULL,MF_AUX}
    };
    assert(mf_model_create("Reservorio & prueba",&m)==MF_OK);
    for (size_t i=0;i<4;++i) assert(mf_add_entity(m,&specs[i])==MF_OK);
    assert(mf_set_initial(m,"V",10)==MF_OK);
    assert(mf_set_initial(m,"K",0.2)==MF_OK);
    assert(mf_set_expression(m,"Q","K * V")==MF_OK);
    assert(mf_set_expression(m,"A","Q + 1")==MF_OK);
    mf_flow_spec flow={"Q","V",NULL,0};
    assert(mf_bind_flow(m,&flow)==MF_OK);
    assert(mf_compile(m,&a)==MF_OK);
    FILE *f=tmpfile(); assert(f);
    int loss=0;
    assert(mf_export_xmile(a,f,&loss)==MF_OK && loss==1);
    rewind(f); assert(mf_import_xmile(f,&n)==MF_OK); fclose(f);
    assert(mf_compile(n,&b)==MF_OK);
    double values[]={10,0,0,0}, x[4],y[4];
    assert(mf_evaluate(a,values,4,x,4)==MF_OK);
    assert(mf_evaluate(b,values,4,y,4)==MF_OK);
    for (size_t i=0;i<4;++i) assert(fabs(x[i]-y[i])<1e-12);
    double sa[1],sb[1],ext[4]={0};
    assert(mf_dynamic_initial(a,sa,1)==MF_OK);
    assert(mf_dynamic_initial(b,sb,1)==MF_OK);
    assert(mf_dynamic_field(a,sa,1,ext,4,x,1)==MF_OK);
    assert(mf_dynamic_field(b,sb,1,ext,4,y,1)==MF_OK);
    assert(fabs(x[0]-y[0])<1e-12);
    mf_compiled_destroy(a); mf_compiled_destroy(b); mf_model_destroy(m); mf_model_destroy(n);
    const char *bad[]={"<xmile/>",
        "<!DOCTYPE xmile [<!ENTITY x 'x'>]><xmile/>",
        "<xmile xmlns='http://docs.oasis-open.org/xmile/ns/XMILE/v1.0' version='1.0'><model name='X'><variables><unknown/></variables></model></xmile>",
        "<xmile xmlns='http://docs.oasis-open.org/xmile/ns/XMILE/v1.0' version='1.0'><model name='X'><variables><stock name='V'><eqn>1</eqn><units>m3</units><inflow>missing</inflow></stock></variables></model></xmile>"};
    for (size_t i=0;i<sizeof(bad)/sizeof(bad[0]);++i) {
        n=NULL; assert(read_xml(bad[i],&n)!=MF_OK && !n);
    }
    return 0;
}
