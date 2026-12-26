#ifndef VMAR_MODELFSTC_EQUDIF_ADAPTER_H
#define VMAR_MODELFSTC_EQUDIF_ADAPTER_H
#include "vmar_modelfstc/session.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Contrasta un campo lineal A*x+B*u suministrado por el usuario en un punto.
   A y B son row-major. El consumidor define el orden y la correspondencia.
   Solo disponible al enlazar vmar_modelfstc_equdif. */
mf_status mf_equdif_compare_linear(const mf_session *session, const double *a, size_t na,
    const double *b, size_t nb, const double *state, size_t n,
    const double *input, size_t nu, const double *external, size_t entities,
    double *max_abs_error);
#ifdef __cplusplus
}
#endif
#endif
