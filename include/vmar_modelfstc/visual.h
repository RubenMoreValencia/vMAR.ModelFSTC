#ifndef VMAR_MODELFSTC_VISUAL_H
#define VMAR_MODELFSTC_VISUAL_H
#include <stdio.h>
#include "vmar_modelfstc/causal.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { MF_VIS_DOT, MF_VIS_MERMAID } mf_visual_format;
typedef struct {
    int show_values, show_units, show_signs, show_legend, compact;
} mf_visual_options;
/* values es opcional y sigue el orden de entidades de mf_evaluate.
   compact oculta constantes y dependencias hacia ellas. El flujo físico se conserva. */
void mf_visual_options_default(mf_visual_options *options);
mf_status mf_visual_forrester(const mf_compiled *model, mf_visual_format format,
    const mf_visual_options *options, const double *values, size_t count, FILE *stream);
mf_status mf_visual_causal(const mf_compiled *model, const mf_causal_graph *graph,
    mf_visual_format format, const mf_visual_options *options, const double *values,
    size_t count, FILE *stream);
/* Conveniencia para bindings. El llamador controla la ruta de salida. */
mf_status mf_visual_write_path(const mf_compiled *model, const mf_causal_graph *graph,
    mf_visual_format format, const mf_visual_options *options, const double *values,
    size_t count, const char *path);
#ifdef __cplusplus
}
#endif
#endif
