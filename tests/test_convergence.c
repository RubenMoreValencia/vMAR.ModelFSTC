#include "vmar_modelfstc/session.h"
#include <assert.h>
#include <math.h>

static double solve(const mf_session *s, int steps)
{
    double x=10, u[5]={0,0,0,0,3}, dt=4.0/steps;
    for (int i=0;i<steps;++i) {
        double k1,k2,k3,k4,trial=x;
        assert(mf_session_field(s,&trial,1,u,5,&k1,1)==MF_OK);
        trial=x+dt*k1/2;
        assert(mf_session_field(s,&trial,1,u,5,&k2,1)==MF_OK);
        trial=x+dt*k2/2;
        assert(mf_session_field(s,&trial,1,u,5,&k3,1)==MF_OK);
        trial=x+dt*k3;
        assert(mf_session_field(s,&trial,1,u,5,&k4,1)==MF_OK);
        x+=dt*(k1+2*k2+2*k3+k4)/6;
    }
    return x;
}
int main(int argc,char **argv)
{
    assert(argc==2);
    mf_session *s=NULL;
    assert(mf_session_open(argv[1],&s)==MF_OK);
    double exact=15+(10-15)*exp(-0.2*4);
    double e1=fabs(solve(s,10)-exact),e2=fabs(solve(s,20)-exact),e3=fabs(solve(s,40)-exact);
    assert(e1>e2 && e2>e3 && e3>0);
    assert(e1/e2>12 && e1/e2<20 && e2/e3>12 && e2/e3<20);
    mf_session_close(s); return 0;
}
