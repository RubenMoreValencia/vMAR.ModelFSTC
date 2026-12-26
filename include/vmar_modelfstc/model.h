#ifndef VMAR_MODELFSTC_MODEL_H
#define VMAR_MODELFSTC_MODEL_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* API experimental 0.x. */
typedef struct mf_model mf_model;
typedef struct mf_compiled mf_compiled;

typedef enum {
    MF_OK = 0,
    MF_ERR_ARGUMENT,
    MF_ERR_DUPLICATE,
    MF_ERR_REFERENCE,
    MF_ERR_UNIT,
    MF_ERR_EXPRESSION,
    MF_ERR_CYCLE,
    MF_ERR_DOMAIN,
    MF_ERR_MEMORY,
    MF_ERR_UNSUPPORTED,
    MF_ERR_IO
} mf_status;

typedef enum {
    MF_STOCK, MF_FLOW, MF_AUX, MF_CONSTANT, MF_INPUT, MF_DELAY
} mf_kind;

typedef enum {
    MF_SIGN_UNKNOWN, MF_SIGN_POSITIVE, MF_SIGN_NEGATIVE,
    MF_SIGN_CONDITIONAL, MF_SIGN_ZERO
} mf_sign;

typedef struct {
    const char *id;
    const char *label;
    const char *unit_id;
    const char *source;
    mf_kind kind;
} mf_entity_spec;

typedef struct {
    const char *flow_id;
    const char *origin_id;      /* NULL: frontera externa */
    const char *destination_id; /* NULL: frontera externa */
    int signed_flow;
} mf_flow_spec;

typedef struct {
    const char *source_id;
    const char *target_id;
    mf_sign sign;
    const char *domain;
    const char *evidence;
} mf_causal_spec;

typedef struct {
    mf_status status;
    const char *entity_id;
    const char *message;
} mf_diagnostic;

/* Diagnóstico por valor. Línea/columna empiezan en 1; 0 indica desconocido.
   Los textos se truncan al tamaño de los campos, siempre terminados en NUL. */
typedef struct {
    mf_status status;
    size_t line, column, offset;
    char entity_id[128], field[64], message[256];
} mf_error_info;
/* Copia las especificaciones. Los punteros devueltos por consultas son prestados. */
mf_status mf_model_create(const char *name, mf_model **out);
void mf_model_destroy(mf_model *model);
mf_status mf_add_entity(mf_model *model, const mf_entity_spec *spec);
mf_status mf_set_expression(mf_model *model, const char *id, const char *expression);
mf_status mf_set_initial(mf_model *model, const char *id, double value);
mf_status mf_bind_flow(mf_model *model, const mf_flow_spec *spec);
/* Factores convierten una tasa a unidades de cada nivel por unidad de tiempo. */
mf_status mf_bind_flow_scaled(mf_model *model, const mf_flow_spec *spec,
                              double origin_factor, double destination_factor);
mf_status mf_add_causal_hypothesis(mf_model *model, const mf_causal_spec *spec);
mf_status mf_validate(mf_model *model);
mf_status mf_compile(const mf_model *model, mf_compiled **out);
void mf_compiled_destroy(mf_compiled *compiled);
size_t mf_compiled_entity_count(const mf_compiled *compiled);
const mf_entity_spec *mf_compiled_entity_at(const mf_compiled *compiled, size_t index);
/* Orden de filas y columnas: orden de declaración de niveles y flujos. */
mf_status mf_balance_shape(const mf_compiled *compiled, size_t *stocks, size_t *flows);
const char *mf_balance_stock_id(const mf_compiled *compiled, size_t index);
const char *mf_balance_flow_id(const mf_compiled *compiled, size_t index);
/* Extremos prestados del flujo. NULL representa la frontera externa. */
mf_status mf_compiled_flow_ends(const mf_compiled *compiled, const char *id,
    const char **origin, const char **destination);
/* Matriz en orden de filas, y tasas de nivel. No modifica la salida ante error. */
mf_status mf_balance_incidence(const mf_compiled *compiled, double *matrix, size_t capacity);
mf_status mf_balance_evaluate(const mf_compiled *compiled, const double *rates,
                              size_t rate_count, double *derivative, size_t capacity);
/* Evaluación en orden de declaración. Para STOCK, INPUT y DELAY se leen values.
   CONSTANT usa su valor inicial; AUX y FLOW se calculan. Salida atómica. */
mf_status mf_evaluate(const mf_compiled *compiled, const double *values,
                      size_t value_count, double *output, size_t capacity);
/* Índices de dependencias directas, en orden de declaración. Con indices=NULL y
   capacity=0 se consulta solo count. */
mf_status mf_dependencies(const mf_compiled *compiled, const char *id,
                          size_t *indices, size_t capacity, size_t *count);
size_t mf_diagnostic_count(const mf_model *model);
const mf_diagnostic *mf_diagnostic_at(const mf_model *model, size_t index);

#ifdef __cplusplus
}
#endif
#endif
