#include "vmar_modelfstc/session.h"
#include "vmar_modelfstc/vmar_adapter.h"
#include <assert.h>
#include <math.h>
static mf_status pulse(double t,double *values,size_t count,void *context)
{
    (void)context;
    if (count<11) return MF_ERR_ARGUMENT;
    values[10]=0.2*exp(-t*t);
    return MF_OK;
}
int main(int argc,char **argv)
{
    assert(argc==2);
    mf_session *s=NULL; assert(mf_session_open(argv[1],&s)==MF_OK);
    mf_vmar_context *ctx=NULL;
    assert(mf_vmar_context_create(mf_session_compiled(s),pulse,NULL,&ctx)==MF_OK);
    double initial[5], coarse[55], fine[105]; size_t n=0;
    assert(mf_session_initial(s,initial,5)==MF_OK);
    assert(mf_vmar_integrate(ctx,VMAR_RK4,0,0.1,10,initial,5,coarse,55,&n)==MF_OK && n==11);
    assert(mf_vmar_integrate(ctx,VMAR_RK4,0,0.05,20,initial,5,fine,105,&n)==MF_OK && n==21);
    assert(coarse[54]<6 && fabs(coarse[54]-fine[104])<1e-5);
    assert(mf_vmar_integrate(ctx,VMAR_RK4,0,0,10,initial,5,coarse,55,&n)!=MF_OK && n==0);
    mf_vmar_context_destroy(ctx); mf_session_close(s); return 0;
}
