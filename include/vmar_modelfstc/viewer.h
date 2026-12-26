#ifndef VMAR_MODELFSTC_VIEWER_H
#define VMAR_MODELFSTC_VIEWER_H
#include "vmar_modelfstc/model.h"
#include <stdio.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Valores por fila en orden de entidad, obtenidos con mf_dynamic_values.
   El llamador conserva los buffers durante la exportación. */
typedef struct {
    const char *name;
    const double *times;
    const double *values;
    size_t rows, entities;
} mf_viewer_series;
/* HTML autónomo. No integra ni ejecuta código del modelo en el navegador. */
mf_status mf_export_viewer(const mf_compiled *model, const mf_viewer_series *series,
                           size_t count, FILE *stream);
mf_status mf_viewer_write_path(const mf_compiled *model, const mf_viewer_series *series,
                              size_t count, const char *path);
#ifdef __cplusplus
}
#endif
#endif
