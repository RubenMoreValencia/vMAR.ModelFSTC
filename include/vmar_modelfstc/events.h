#ifndef VMAR_MODELFSTC_EVENTS_H
#define VMAR_MODELFSTC_EVENTS_H
#include "vmar_modelfstc/delay.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { MF_EVENT_STOCK_SET, MF_EVENT_STOCK_ADD, MF_EVENT_INPUT_SET } mf_event_kind;
typedef struct {
    double time;
    mf_event_kind kind;
    const char *id;
    double value;
} mf_event;
/* step integra [time,time+step] con entradas sustituidas constantes.
   overrides y active siguen el orden de entidades. No deben modificarse. */
typedef mf_status (*mf_event_step_fn)(double time,double step,const double *state,
    size_t states,const double *overrides,const unsigned char *active,size_t entities,
    double *next,void *user);
/* Muestras estrictamente crecientes. Eventos ordenados por tiempo, dentro del
   intervalo cerrado. Empates en orden de entrada. Las muestras en un evento
   reflejan el estado posterior. Los índices de stock siguen mf_balance_stock_id.
   initial es anterior a eventos en times[0]. written cuenta filas completas.
   El callback recibe las entradas activas hasta el próximo cambio. */
mf_status mf_events_integrate(const mf_compiled *model,mf_event_step_fn step,void *user,
    const double *times,size_t samples,const double *initial,size_t states,
    const mf_event *events,size_t event_count,double *trajectory,size_t capacity,
    size_t *written);
#ifdef __cplusplus
}
#endif
#endif
