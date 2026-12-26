#include "vmar_modelfstc/pipeline.h"
#include <assert.h>
#include <math.h>
int main(void)
{
    mf_pipeline_history *h=NULL;double v=99;
    assert(mf_pipeline_create(0,2,-1,&h)==MF_OK);
    assert(mf_pipeline_value(h,-1,&v)==MF_OK && v==-1);
    assert(mf_pipeline_value(h,0,&v)==MF_OK && v==2);
    assert(mf_pipeline_append(h,2,6)==MF_OK);
    assert(mf_pipeline_value(h,1,&v)==MF_OK && fabs(v-4)<1e-12);
    assert(mf_pipeline_append(h,2,9)==MF_ERR_ARGUMENT);
    v=99;assert(mf_pipeline_value(h,3,&v)==MF_ERR_REFERENCE && v==99);
    assert(mf_pipeline_append(h,NAN,1)==MF_ERR_DOMAIN);
    mf_pipeline_destroy(h);return 0;
}
