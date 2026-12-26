#include "vmar_modelfstc/equdif_adapter.h"
#include <assert.h>
int main(int argc,char **argv)
{
    assert(argc==2);
    mf_session *s=NULL;
    assert(mf_session_open(argv[1],&s)==MF_OK);
    double a[]={-0.2},b[]={1},x[]={10},u[]={3},ext[]={0,0,0,0,3},err=-1;
    assert(mf_equdif_compare_linear(s,a,1,b,1,x,1,u,1,ext,5,&err)==MF_OK && err<1e-12);
    mf_session_close(s); return 0;
}
