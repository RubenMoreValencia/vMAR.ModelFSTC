#ifndef VMAR_MODELFSTC_ADAPTER_H
#define VMAR_MODELFSTC_ADAPTER_H
#include "vmar_modelfstc/delay.h"
#include "vmar_modelfstc/events.h"
#include <vmar/vmar.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef struct mf_vmar_context mf_vmar_context;
/* Completa las entradas INPUT por índice de entidad para el tiempo indicado. */
typedef mf_status (*mf_external_fn)(double time, double *values, size_t count, void *user);
/* compiled debe vivir más que context. Cada contexto es para un consumidor simultáneo. */
mf_status mf_vmar_context_create(const mf_compiled *compiled, mf_external_fn external,
                                 void *user, mf_vmar_context **out);
void mf_vmar_context_destroy(mf_vmar_context *context);
vmar_status mf_vmar_field(double time, const double *state, size_t dimension,
                          double *derivative, void *context);
mf_status mf_vmar_workspace(vmar_integrator method, size_t dimension, size_t *required);
mf_status mf_vmar_step(mf_vmar_context *context, vmar_integrator method,
    double time, double step, const double *state, size_t dimension,
    double *workspace, size_t workspace_doubles, double *next_state);
/* Trayectoria por pasos fijos. Salida por filas (steps+1)*states, incluida inicial.
   written cuenta filas completas; en fallo conserva las filas anteriores. */
mf_status mf_vmar_integrate(mf_vmar_context *context, vmar_integrator method,
    double t0, double step, size_t steps, const double *initial, size_t states,
    double *trajectory, size_t capacity, size_t *written);
/* Integra con cortes en eventos. external es opcional y aporta entradas
   basales; sin callback las entradas basales valen cero. */
mf_status mf_vmar_integrate_events(const mf_compiled *model,vmar_integrator method,
    mf_external_fn external,void *user,const double *times,size_t samples,
    const double *initial,size_t states,const mf_event *events,size_t event_count,
    double *trajectory,size_t capacity,size_t *written);
#ifdef __cplusplus
}
#endif
#endif
