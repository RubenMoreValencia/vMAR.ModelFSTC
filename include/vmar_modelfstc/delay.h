#ifndef VMAR_MODELFSTC_DELAY_H
#define VMAR_MODELFSTC_DELAY_H
#include "vmar_modelfstc/model.h"

#ifdef __cplusplus
extern "C" {
#endif
#define MF_DELAY_MAX_STAGES 64
/* El nivel DELAY debe existir. tau es el tiempo medio total, en unidades de tiempo del modelo. */
mf_status mf_configure_delay(mf_model *model, const char *id, const char *target_expression,
                             double tau, size_t stages, double initial);
/* Estado: stocks primero, después etapas de cada retardo en orden de declaración. */
mf_status mf_dynamic_shape(const mf_compiled *compiled, size_t *states, size_t *entities);
mf_status mf_dynamic_initial(const mf_compiled *compiled, double *state, size_t capacity);
/* external_values usa el orden de entidades. Solo INPUT lee su valor de ese vector.
   Las derivadas se escriben de forma atómica. La integración temporal corresponde al consumidor. */
/* Valores evaluados por entidad a partir del estado dinámico y las entradas. */
mf_status mf_dynamic_values(const mf_compiled *compiled, const double *state, size_t states,
    const double *external, size_t entities, double *values, size_t capacity);
mf_status mf_dynamic_field(const mf_compiled *compiled, const double *state, size_t state_count,
                           const double *external_values, size_t entity_count,
                           double *derivative, size_t capacity);
#ifdef __cplusplus
}
#endif
#endif
