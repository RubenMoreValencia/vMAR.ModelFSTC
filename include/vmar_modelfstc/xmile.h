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
#ifdef __cplusplus
}
#endif
#endif
