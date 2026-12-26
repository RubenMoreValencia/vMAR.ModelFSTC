#include "vmar_modelfstc/export.h"
#include "vmar_modelfstc/delay.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc,char **argv)
{
    if (argc!=2) { fprintf(stderr,"Uso: mf_export_example directorio_existente\n"); return 2; }
    mf_model *m=NULL; mf_compiled *c=NULL; mf_causal_graph *g=NULL;
    mf_entity_spec entities[]={
        {"V","Volumen","m3","ejemplo",MF_STOCK},
        {"I","Entrada","m3/d","ejemplo",MF_FLOW},
        {"Q","Descarga","m3/d","ejemplo",MF_FLOW},
        {"K","Coeficiente","1/d","ejemplo",MF_CONSTANT},
        {"U","Aporte externo","m3/d","ejemplo",MF_INPUT},
        {"D","Descarga percibida","m3/d","ejemplo",MF_DELAY}
    };
    mf_flow_spec in={"I",NULL,"V",0},out={"Q","V",NULL,0};
    int rc=1;
    if (mf_model_create("Reservorio",&m)!=MF_OK) goto done;
    for (size_t i=0;i<6;++i) if (mf_add_entity(m,&entities[i])!=MF_OK) goto done;
    if (mf_set_initial(m,"V",10)!=MF_OK || mf_set_initial(m,"K",0.2)!=MF_OK ||
        mf_set_expression(m,"I","U")!=MF_OK || mf_set_expression(m,"Q","K * V")!=MF_OK ||
        mf_bind_flow(m,&in)!=MF_OK || mf_bind_flow(m,&out)!=MF_OK ||
        mf_configure_delay(m,"D","Q",2,1,2)!=MF_OK || mf_compile(m,&c)!=MF_OK) goto done;
    double values[6]={10,0,0,0,3,2};
    if (mf_causal_graph_create(c,values,6,1e-5,1e-7,&g)!=MF_OK) goto done;
    const char *names[]={"modelo.json","forrester.dot","forrester.mmd","causal.dot","causal.mmd"};
    for (size_t i=0;i<5;++i) {
        char path[4096];
        int n=snprintf(path,sizeof(path),"%s/%s",argv[1],names[i]);
        if (n<0 || (size_t)n>=sizeof(path)) goto done;
        FILE *f=fopen(path,"wx");
        if (!f) { fprintf(stderr,"No se pudo crear %s (puede existir)\n",path); goto done; }
        mf_status status= i==0 ? mf_export_json(c,g,f) :
            i==1 ? mf_export_forrester_dot(c,f) : i==2 ? mf_export_forrester_mermaid(c,f) :
            i==3 ? mf_export_causal_dot(g,f) : mf_export_causal_mermaid(g,f);
        int closed=fclose(f);
        if (status!=MF_OK || closed!=0) goto done;
        puts(path);
    }
    rc=0;
done:
    mf_causal_graph_destroy(g); mf_compiled_destroy(c); mf_model_destroy(m);
    return rc;
}
