#ifndef VMAR_MODELFSTC_IMPORT_H
#define VMAR_MODELFSTC_IMPORT_H
#include <stdio.h>
#include "vmar_modelfstc/model.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Lee el intercambio JSON 0.1. El llamador administra el stream.
   En caso de error *out queda NULL. La entrada se consume hasta EOF o error. */
mf_status mf_import_json(FILE *stream, mf_model **out);
mf_status mf_import_json_ex(FILE *stream, mf_model **out, mf_error_info *error);
#ifdef __cplusplus
}
#endif
#endif
