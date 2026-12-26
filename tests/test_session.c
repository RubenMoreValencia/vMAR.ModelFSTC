#include "vmar_modelfstc/session.h"
#include <assert.h>
#include <math.h>
int main(int argc,char **argv)
{
    assert(argc==2);
    mf_session *s=NULL;
    assert(mf_session_open(argv[1],&s)==MF_OK);
    size_t n=0,e=0;
    assert(mf_session_shape(s,&n,&e)==MF_OK && n==1 && e==5);
    double x[1],u[5]={0,0,0,0,3},dx[1];
    assert(mf_session_initial(s,x,n)==MF_OK && fabs(x[0]-10)<1e-12);
    assert(mf_session_field(s,x,n,u,e,dx,n)==MF_OK && fabs(dx[0]-1)<1e-12);
    assert(mf_session_field(s,x,0,u,e,dx,n)!=MF_OK);
    mf_session_close(s);
    return 0;
}
