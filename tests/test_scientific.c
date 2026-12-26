#include "vmar_modelfstc/session.h"
#include "vmar_modelfstc/import.h"
#include "vmar_modelfstc/causal.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *name;
    size_t entities;
    double forcing, a, b, c;
} case_spec;
/* x' = a - b*x - c*x*x. Valores en unidades por dia. */
static const case_spec cases[]={
    {"reservorio",5,3,3,0.2,0},
    {"contaminante",5,1.5,1.5,0.05,0},
    {"salud_sis",6,0,0,-0.2,0.003},
    {"capital",5,2,2,0.08,0}
};
static double reference(const case_spec *c,double t)
{
    const double x0=10;
    if (c->c==0) {
        double equilibrium=c->a/c->b;
        return equilibrium+(x0-equilibrium)*exp(-c->b*t);
    }
    double r=-c->b, e=exp(r*t);
    return r*x0*e/(r+c->c*x0*(e-1));
}
static double field(const mf_session *s,const case_spec *c,double x)
{
    double external[6]={0}, dx=0;
    if (c->entities==5) external[4]=c->forcing;
    assert(mf_session_field(s,&x,1,external,c->entities,&dx,1)==MF_OK);
    return dx;
}
static void structural(const char *path,const case_spec *spec)
{
    FILE *f=fopen(path,"rb"); assert(f);
    mf_model *m=NULL; mf_compiled *compiled=NULL; mf_causal_graph *g=NULL;
    assert(mf_import_json(f,&m)==MF_OK); fclose(f);
    assert(mf_compile(m,&compiled)==MF_OK);
    double values[6]={10,0,0,0,0,0};
    if (spec->entities==5) values[4]=spec->forcing;
    assert(mf_causal_graph_create(compiled,values,spec->entities,1e-5,1e-7,&g)==MF_OK);
    int incoming=0,outgoing=0,feedback=0;
    for (size_t i=0;i<mf_causal_edge_count(g);++i) {
        const mf_edge *e=mf_causal_edge_at(g,i);
        if (e->kind==MF_EDGE_BALANCE && e->source==1 && e->target==0 &&
            e->sign==MF_SIGN_POSITIVE) incoming=1;
        if (e->kind==MF_EDGE_BALANCE && e->source==2 && e->target==0 &&
            e->sign==MF_SIGN_NEGATIVE) outgoing=1;
        if (e->kind==MF_EDGE_EXPRESSION && e->source==0 && e->target==2 &&
            e->sign==MF_SIGN_POSITIVE) feedback=1;
    }
    assert(incoming && outgoing && feedback);
    mf_causal_graph_destroy(g); mf_compiled_destroy(compiled); mf_model_destroy(m);
}
int main(int argc,char **argv)
{
    assert(argc==3);
    FILE *report=fopen(argv[2],"w"); assert(report);
    fprintf(report,"caso,derivada_inicial,sensibilidad,estado_t5,referencia_t5,error_absoluto\n");
    for (size_t i=0;i<sizeof(cases)/sizeof(cases[0]);++i) {
        const case_spec *c=&cases[i];
        char path[4096];
        int len=snprintf(path,sizeof(path),"%s/%s.json",argv[1],c->name);
        assert(len>0 && (size_t)len<sizeof(path));
        structural(path,c);
        mf_session *s=NULL;
        assert(mf_session_open(path,&s)==MF_OK);
        size_t n=0,e=0;
        assert(mf_session_shape(s,&n,&e)==MF_OK && n==1 && e==c->entities);
        double x=0;
        assert(mf_session_initial(s,&x,1)==MF_OK && x==10);
        double initial=field(s,c,x), expected=c->a-c->b*x-c->c*x*x;
        assert(fabs(initial-expected)<1e-10);
        double h=1e-4;
        double sensitivity=(field(s,c,x+h)-field(s,c,x-h))/(2*h);
        assert(fabs(sensitivity-(-c->b-2*c->c*x))<1e-7);
        assert(field(s,c,0)>=-1e-12);
        if (c->c>0) assert(field(s,c,100)<=1e-12);
        const double dt=0.05;
        for (int step=0;step<100;++step) {
            double k1=field(s,c,x);
            double k2=field(s,c,x+dt*k1/2);
            double k3=field(s,c,x+dt*k2/2);
            double k4=field(s,c,x+dt*k3);
            x+=dt*(k1+2*k2+2*k3+k4)/6;
            assert(isfinite(x) && x>=0 && (c->c==0 || x<=100));
        }
        double ref=reference(c,5),error=fabs(x-ref);
        assert(error<1e-6);
        fprintf(report,"%s,%.12g,%.12g,%.12g,%.12g,%.12g\n",
                c->name,initial,sensitivity,x,ref,error);
        mf_session_close(s);
    }
    assert(fclose(report)==0);
    return 0;
}
