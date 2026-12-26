#include "events_fixture.h"
#include <math.h>
static mf_status advance(double t,double h,const double *x,size_t n,
    const double *v,const unsigned char *active,size_t e,double *next,void *user)
{
    (void)t;(void)user;
    assert(n==1 && e==3);
    next[0]=x[0]+h*(active[1]?v[1]:1.);
    return MF_OK;
}
int main(void)
{
    mf_compiled *c=event_model();
    double times[]={0,1,2}, initial[]={0}, out[]={99,99,99};
    mf_event events[]={{0,MF_EVENT_STOCK_ADD,"X",2},
        {0.5,MF_EVENT_INPUT_SET,"U",4},{1,MF_EVENT_STOCK_SET,"X",10},
        {1,MF_EVENT_STOCK_ADD,"X",3},{2,MF_EVENT_STOCK_ADD,"X",5}};
    size_t written=0;
    assert(mf_events_integrate(c,advance,NULL,times,3,initial,1,events,5,out,3,&written)==MF_OK);
    assert(written==3 && fabs(out[0]-2)<1e-12 && fabs(out[1]-13)<1e-12 && fabs(out[2]-22)<1e-12);
    events[1].time=1.5;
    assert(mf_events_integrate(c,advance,NULL,times,3,initial,1,events,5,out,3,&written)==MF_ERR_ARGUMENT);
    assert(written==0);
    events[1].time=0.5; events[1].id="X";
    assert(mf_events_integrate(c,advance,NULL,times,3,initial,1,events,5,out,3,&written)==MF_ERR_REFERENCE);
    assert(written==0);
    mf_compiled_destroy(c);return 0;
}
