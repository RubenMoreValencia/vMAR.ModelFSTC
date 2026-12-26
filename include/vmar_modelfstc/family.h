#ifndef VMAR_MODELFSTC_FAMILY_H
#define VMAR_MODELFSTC_FAMILY_H
#include "vmar_modelfstc/model.h"
#ifdef __cplusplus
extern "C" {
#endif
#define MF_FAMILY_MAX_RANK 4
#define MF_FAMILY_MAX_ELEMENTS 4096
#define MF_FAMILY_ID_CAPACITY 256

typedef struct {
    const char *name;
    const char *const *labels;
    size_t count;
} mf_dimension;

/* Metadatos por miembro. Las cadenas devueltas son prestadas hasta destruir
   el modelo compilado. Los índices empiezan en cero. */
typedef struct {
    const char *base;
    size_t rank;
    const char *dimension[MF_FAMILY_MAX_RANK];
    const char *label[MF_FAMILY_MAX_RANK];
    size_t index[MF_FAMILY_MAX_RANK];
    size_t ordinal;
} mf_family_member;

mf_status mf_set_family_member(mf_model *model, const char *id,
    const char *base, const mf_dimension *dimensions, const size_t *indices,
    size_t rank, size_t ordinal);
/* Devuelve MF_ERR_REFERENCE si la entidad no pertenece a una familia. */
mf_status mf_compiled_family_at(const mf_compiled *compiled, size_t entity_index,
    mf_family_member *out);
/* Derivadas de stocks de una familia, en orden de declaración de entidades.
   rates sigue el orden global de flujos. Consulta tamaño con out=NULL, capacity=0.
   No modifica out si falla. Solo admite miembros de tipo stock. */
mf_status mf_family_balance(const mf_compiled *compiled, const char *base,
    const double *rates, size_t rate_count, double *out, size_t capacity,
    size_t *written);

/* id y expression son prestados durante la llamada al callback.
   indices sigue el orden declarado de dimensiones, la última varía más rápido. */
typedef mf_status (*mf_family_emit)(const char *id, const char *expression,
    const size_t *indices, size_t rank, size_t ordinal, void *user);

/* Expande Base__Etiqueta1__Etiqueta2. En la expresión {Referencia} se
   convierte en Referencia__Etiqueta1__Etiqueta2. Los nombres sin llaves
   permanecen escalares. Un callback puede detener la expansión con un error.
   Las emisiones anteriores al error permanecen bajo responsabilidad del llamador. */
mf_status mf_family_expand(const char *base, const mf_dimension *dimensions,
    size_t rank, const char *expression, mf_family_emit emit, void *user);
#ifdef __cplusplus
}
#endif
#endif
