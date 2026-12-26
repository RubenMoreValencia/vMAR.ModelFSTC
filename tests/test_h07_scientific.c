#include "vmar_modelfstc/session.h"
#include "vmar_modelfstc/delay.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void chain(const char *path)
{
    mf_session *s=NULL;assert(mf_session_open(path,&s)==MF_OK);
    const mf_compiled *c=mf_session_compiled(s);
    size_t n=0,e=0;assert(mf_session_shape(s,&n,&e)==MF_OK && n==5);
    size_t u=0;assert(mf_session_entity_index(s,"U",&u)==MF_OK);
    double *ext=calloc(e,sizeof(double)),*v=calloc(e,sizeof(double));
    assert(ext && v);
    double x[]={10,20,30,40,50},dx[5];
    ext[u]=100;
    assert(mf_session_field(s,x,5,ext,e,dx,5)==MF_OK);
    assert(mf_dynamic_values(c,x,5,ext,e,v,e)==MF_OK);
    double sum=0,loss=0;
    for (size_t i=0;i<5;++i) { sum+=dx[i];loss+=0.02*x[i]; }
    size_t sale=0;assert(mf_session_entity_index(s,"Salida5",&sale)==MF_OK);
    assert(fabs(sum-(100-v[sale]-loss))<1e-10);
    ext[u]=0;
    assert(mf_session_field(s,x,5,ext,e,dx,5)==MF_OK);
    sum=0;for (size_t i=0;i<5;++i) sum+=dx[i];
    assert(fabs(sum-(-0.8*x[4]-loss))<1e-10);
    free(ext);free(v);mf_session_close(s);
}
static void renal(const char *path)
{
    mf_session *s=NULL;assert(mf_session_open(path,&s)==MF_OK);
    size_t n=0,e=0,u=0;assert(mf_session_shape(s,&n,&e)==MF_OK && n==2);
    assert(mf_session_entity_index(s,"U",&u)==MF_OK);
    double *ext=calloc(e,sizeof(double));assert(ext);
    double x[]={12,8},dx[2];ext[u]=4;
    assert(mf_session_field(s,x,2,ext,e,dx,2)==MF_OK);
    assert(fabs(dx[0]+2)<1e-12 && fabs(dx[1]-2)<1e-12);
    assert(fabs(dx[0]+dx[1]-(4-0.5*x[1]))<1e-12);
    free(ext);mf_session_close(s);
}
int main(int argc,char **argv)
{
    assert(argc==3);chain(argv[1]);renal(argv[2]);return 0;
}
