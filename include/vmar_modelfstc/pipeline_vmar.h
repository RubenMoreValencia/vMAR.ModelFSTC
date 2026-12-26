#ifndef VMAR_MODELFSTC_PIPELINE_VMAR_H
#define VMAR_MODELFSTC_PIPELINE_VMAR_H
#include "vmar_modelfstc/vmar_adapter.h"
#include "vmar_modelfstc/pipeline.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Un canal de transporte. source_id identifica una entidad evaluable y
   input_id una entrada. past es la señal anterior a times[0]. max_step
   debe ser positivo y <= tau. Las filas son estados en times.
   La historia se interpola linealmente. written cuenta filas completas. */
mf_status mf_vmar_pipeline(const mf_compiled *model,vmar_integrator method,
    const char *source_id,const char *input_id,double tau,double past,double max_step,
    mf_external_fn external,void *user,const double *times,size_t samples,
    const double *initial,size_t states,double *trajectory,size_t capacity,size_t *written);
#ifdef __cplusplus
}
#endif
#endif
