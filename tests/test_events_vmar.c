#include "events_fixture.h"
#include "vmar_modelfstc/vmar_adapter.h"
#include <math.h>
static mf_status baseline(double t,double *v,size_t n,void *user)
{
    (void)t;(void)user; assert(n==3);v[1]=1;return MF_OK;
}
int main(void)
{
    mf_compiled *c=event_model();
    double times[]={0,1,2}, x[]={0}, out[3];
    mf_event ev[]={{0.5,MF_EVENT_INPUT_SET,"U",4},{1,MF_EVENT_STOCK_ADD,"X",2}};
    size_t written=0;
    assert(mf_vmar_integrate_events(c,VMAR_RK4,baseline,NULL,times,3,x,1,ev,2,out,3,&written)==MF_OK);
    assert(written==3 && fabs(out[1]-4.5)<1e-12 && fabs(out[2]-8.5)<1e-12);
    assert(mf_vmar_integrate_events(c,VMAR_EULER,NULL,NULL,times,3,x,1,ev,2,out,3,&written)==MF_OK);
    assert(fabs(out[1]-4)<1e-12 && fabs(out[2]-8)<1e-12);
    mf_compiled_destroy(c);return 0;
}
