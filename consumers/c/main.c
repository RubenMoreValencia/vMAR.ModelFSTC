#include <vmar_modelfstc/session.h>
#include <stdio.h>
int main(int argc,char **argv)
{
    if (argc!=2) return 2;
    mf_session *s=NULL;
    mf_status st=mf_session_open(argv[1],&s);
    if (st!=MF_OK) { fprintf(stderr,"%s\n",mf_status_name(st)); return 1; }
    size_t n=0,e=0;
    double x[1],u[5]={0,0,0,0,3},dx[1];
    int ok=mf_session_shape(s,&n,&e)==MF_OK && n==1 && e==5 &&
        mf_session_initial(s,x,1)==MF_OK && mf_session_field(s,x,n,u,e,dx,1)==MF_OK;
    if (ok) printf("V=%.6f dV/dt=%.6f\n",x[0],dx[0]);
    mf_session_close(s); return ok?0:1;
}
