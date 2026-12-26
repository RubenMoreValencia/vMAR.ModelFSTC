#ifndef VMAR_MODELFSTC_EXPORT_H
#define VMAR_MODELFSTC_EXPORT_H
#include <stdio.h>
#include "vmar_modelfstc/causal.h"

#ifdef __cplusplus
extern "C" {
#endif
/* El llamador abre y cierra FILE. Las funciones vacían el búfer y reportan errores
   de escritura. Un error puede dejar contenido parcial en el destino. */
mf_status mf_export_json(const mf_compiled *model, const mf_causal_graph *graph, FILE *stream);
mf_status mf_export_forrester_dot(const mf_compiled *model, FILE *stream);
mf_status mf_export_forrester_mermaid(const mf_compiled *model, FILE *stream);
mf_status mf_export_causal_dot(const mf_causal_graph *graph, FILE *stream);
mf_status mf_export_causal_mermaid(const mf_causal_graph *graph, FILE *stream);
#ifdef __cplusplus
}
#endif
#endif
