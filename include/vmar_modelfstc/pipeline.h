#ifndef VMAR_MODELFSTC_PIPELINE_H
#define VMAR_MODELFSTC_PIPELINE_H
#include "vmar_modelfstc/model.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct mf_pipeline_history mf_pipeline_history;
/* Historia constante antes de t0. El valor en t0 es la primera muestra. */
mf_status mf_pipeline_create(double t0,double initial,double past,mf_pipeline_history **out);
void mf_pipeline_destroy(mf_pipeline_history *history);
/* Muestras estrictamente crecientes. Un fallo conserva la historia. */
mf_status mf_pipeline_append(mf_pipeline_history *history,double time,double value);
/* Interpolación lineal entre muestras; rechaza consultas posteriores al final. */
mf_status mf_pipeline_value(const mf_pipeline_history *history,double time,double *out);
#ifdef __cplusplus
}
#endif
#endif
