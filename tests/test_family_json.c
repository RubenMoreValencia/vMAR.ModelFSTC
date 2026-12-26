#include "vmar_modelfstc/session.h"
#include "vmar_modelfstc/delay.h"
#include <assert.h>
#include <math.h>
int main(int argc,char **argv)
{
    assert(argc==2);
    mf_session *s=NULL;
    assert(mf_session_open(argv[1],&s)==MF_OK);
    size_t n=0,e=0,index=0;
    assert(mf_session_shape(s,&n,&e)==MF_OK && n==4 && e==9);
    assert(mf_session_entity_index(s,"Inventario__Uva__Piura",&index)==MF_OK);
    double x[4],dx[4],u[9]={0};
    assert(mf_session_initial(s,x,4)==MF_OK);
    assert(mf_session_field(s,x,4,u,9,dx,4)==MF_OK);
    for (size_t i=0;i<4;++i) assert(fabs(dx[i]+10.)<1e-12);
    mf_session_close(s);return 0;
}
