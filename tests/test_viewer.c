#include "vmar_modelfstc/viewer.h"
#include "vmar_modelfstc/session.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

int main(int argc,char **argv)
{
    assert(argc==2);
    mf_session *session=NULL;
    assert(mf_session_open(argv[1],&session)==MF_OK);
    const mf_compiled *m=mf_session_compiled(session);
    size_t n=mf_compiled_entity_count(m);
    double times[2]={0,1}, *values=calloc(2*n,sizeof *values);
    assert(values);
    mf_viewer_series series={"</script><b>",times,values,2,n};
    FILE *f=tmpfile();
    assert(f);
    assert(mf_export_viewer(m,&series,1,f)==MF_OK);
    rewind(f);
    char buf[32768]; size_t used=fread(buf,1,sizeof buf-1,f);buf[used]=0;
    assert(strstr(buf,"\\u003c/script\\u003e") && strstr(buf,"\"entities\""));
    times[1]=0;
    assert(mf_export_viewer(m,&series,1,f)==MF_ERR_ARGUMENT);
    times[1]=1;values[0]=NAN;
    assert(mf_export_viewer(m,&series,1,f)==MF_ERR_DOMAIN);
    fclose(f);free(values);mf_session_close(session);
    return 0;
}
