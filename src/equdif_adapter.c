#include "vmar_modelfstc/equdif_adapter.h"
#include <vmar_equdif/equdif.h>
#include <math.h>
#include <stdlib.h>

mf_status mf_equdif_compare_linear(const mf_session *s,const double *a,size_t na,
    const double *b,size_t nb,const double *x,size_t n,const double *u,size_t nu,
    const double *external,size_t entities,double *error)
{
    size_t states=0,e=0;
    if (!s || !a || !b || !x || !u || !external || !error ||
        mf_session_shape(s,&states,&e)!=MF_OK || n!=states || entities!=e ||
        !n || !nu || n>VMAR_EQUDIF_MAX_STATE_DIMENSION ||
        nu>VMAR_EQUDIF_MAX_INPUT_DIMENSION || na!=n*n || nb!=n*nu)
        return MF_ERR_ARGUMENT;
    double c[VMAR_EQUDIF_MAX_STATE_DIMENSION]={0};
    double d[VMAR_EQUDIF_MAX_INPUT_DIMENSION]={0};
    double native[VMAR_EQUDIF_MAX_STATE_DIMENSION], reference[VMAR_EQUDIF_MAX_STATE_DIMENSION];
    c[0]=1;
    vmar_equdif_problem *p=NULL;
    vmar_equdif_status eq=vmar_equdif_problem_state_space((uint32_t)n,(uint32_t)nu,1,
        a,b,c,d,0,x,1,&p);
    if (eq!=VMAR_EQUDIF_OK) return MF_ERR_DOMAIN;
    eq=vmar_equdif_state_space_field(p,0,x,u,reference,(uint32_t)n);
    vmar_equdif_problem_free(p);
    if (eq!=VMAR_EQUDIF_OK) return MF_ERR_DOMAIN;
    mf_status st=mf_session_field(s,x,n,external,e,native,n);
    if (st!=MF_OK) return st;
    double maximum=0;
    for (size_t i=0;i<n;++i) {
        double delta=fabs(native[i]-reference[i]);
        if (!isfinite(delta)) return MF_ERR_DOMAIN;
        if (delta>maximum) maximum=delta;
    }
    *error=maximum; return MF_OK;
}
