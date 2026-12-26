#ifndef VMAR_MODELFSTC_XMILE_H
#define VMAR_MODELFSTC_XMILE_H
#include <stdio.h>
#include "vmar_modelfstc/model.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Subconjunto experimental XMILE 1.0. El exportador rechaza estructuras no soportadas.
   metadata_loss indica pérdida de etiquetas o procedencia. FILE pertenece al llamador. */
mf_status mf_export_xmile(const mf_compiled *model, FILE *stream, int *metadata_loss);
mf_status mf_import_xmile(FILE *stream, mf_model **out);
/* Configuración de simulación XMILE. present=0 indica ausencia.
   method admite "Euler" y "RK4". time_units es una cadena terminada en NUL. */
typedef struct {
    int present;
    double start, stop, dt;
    char method[16], time_units[64];
} mf_xmile_sim_specs;
mf_status mf_import_xmile_ex(FILE *stream,mf_model **out,mf_xmile_sim_specs *specs);
mf_status mf_export_xmile_ex(const mf_compiled *model,FILE *stream,
    const mf_xmile_sim_specs *specs,int *metadata_loss);
#ifdef __cplusplus
}
#endif
#endif
