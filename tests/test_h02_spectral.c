#include "vmar_modelfstc/session.h"
#include <vmar_numalg/dynamics.h>
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static double alpha(const char *path)
{
    mf_session *s=NULL; assert(mf_session_open(path,&s)==MF_OK);
    size_t n=0,ne=0; assert(mf_session_shape(s,&n,&ne)==MF_OK && n==5);
    double x[5],xp[5],xm[5],fp[5],fm[5],jac[25],out[66]={0};
    double *u=calloc(ne,sizeof(*u)); assert(u);
    assert(mf_session_initial(s,x,5)==MF_OK);
    assert(mf_session_field(s,x,5,u,ne,fp,5)==MF_OK);
    for (size_t i=0;i<5;++i) assert(fabs(fp[i])<1e-10);
    const double h=1e-5;
    for (size_t j=0;j<5;++j) {
        memcpy(xp,x,sizeof(x)); memcpy(xm,x,sizeof(x)); xp[j]+=h; xm[j]-=h;
        assert(mf_session_field(s,xp,5,u,ne,fp,5)==MF_OK);
        assert(mf_session_field(s,xm,5,u,ne,fm,5)==MF_OK);
        for (size_t i=0;i<5;++i) jac[5*i+j]=(fp[i]-fm[i])/(2*h);
    }
    int32_t req[7]={10000,1,5,5,5000,25,66},status=0;
    vmar_nah_ffi_v1(req,jac,out,&status); assert(status==0);
    double a=out[50];
    for (size_t i=1;i<5;++i) if (out[50+i]>a) a=out[50+i];
    free(u); mf_session_close(s); return a;
}
int main(int argc,char **argv)
{
    assert(argc==3);
    assert(fabs(alpha(argv[1])-(-0.0119383458248))<1e-7);
    assert(fabs(alpha(argv[2])-0.0398190136337)<1e-7);
    return 0;
}
