#include "vmar_modelfstc/pipeline_vmar.h"
#include "events_fixture.h"
#include <math.h>
int main(void)
{
    mf_compiled *c=event_model();
    double times[]={0,1,2,3},x[]={1},out[4];size_t written=0;
    assert(mf_vmar_pipeline(c,VMAR_RK4,"X","U",1,0,0.125,NULL,NULL,
               times,4,x,1,out,4,&written)==MF_OK);
    assert(written==4);
    assert(fabs(out[0]-1)<1e-12 && fabs(out[1]-1)<1e-12);
    assert(fabs(out[2]-2)<1e-12 && fabs(out[3]-3.5)<1e-12);
    assert(mf_vmar_pipeline(c,VMAR_EULER,"X","U",1,0,2,NULL,NULL,
               times,4,x,1,out,4,&written)==MF_ERR_ARGUMENT && written==0);
    assert(mf_vmar_pipeline(c,VMAR_RK4,"X","X",1,0,0.1,NULL,NULL,
               times,4,x,1,out,4,&written)==MF_ERR_REFERENCE);
    mf_compiled_destroy(c);return 0;
}
