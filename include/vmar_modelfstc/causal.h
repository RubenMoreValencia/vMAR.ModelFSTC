#ifndef VMAR_MODELFSTC_CAUSAL_H
#define VMAR_MODELFSTC_CAUSAL_H
#include "vmar_modelfstc/model.h"

#ifdef __cplusplus
extern "C" {
#endif
typedef struct mf_causal_graph mf_causal_graph;
typedef enum {
    MF_EDGE_EXPRESSION, MF_EDGE_BALANCE, MF_EDGE_HYPOTHESIS, MF_EDGE_DELAY
} mf_edge_kind;
typedef struct {
    size_t source, target;
    mf_edge_kind kind;
    mf_sign sign;
    int has_slopes;
    double slope_left, slope_right;
    const char *domain;
    const char *evidence;
} mf_edge;
/* Signos de expresión: estimaciones locales por diferencias finitas.
   relative_step > 0 y slope_tolerance >= 0. */
mf_status mf_causal_graph_create(const mf_compiled *compiled, const double *values,
    size_t count, double relative_step, double slope_tolerance, mf_causal_graph **out);
void mf_causal_graph_destroy(mf_causal_graph *graph);
size_t mf_causal_node_count(const mf_causal_graph *graph);
const char *mf_causal_node_id(const mf_causal_graph *graph, size_t index);
size_t mf_causal_edge_count(const mf_causal_graph *graph);
const mf_edge *mf_causal_edge_at(const mf_causal_graph *graph, size_t index);
/* Ciclos simples de aristas derivadas, excluye hipótesis y signos localmente nulos.
   El visitante devuelve distinto de cero para detener la búsqueda. */
typedef int (*mf_cycle_visitor)(const size_t *nodes, size_t count, mf_sign sign, void *context);
mf_status mf_causal_cycles(const mf_causal_graph *graph, size_t max_length,
    size_t max_cycles, size_t max_visits, mf_cycle_visitor visitor, void *context,
    size_t *found, int *truncated);
#ifdef __cplusplus
}
#endif
#endif
