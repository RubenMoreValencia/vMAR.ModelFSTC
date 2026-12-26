#ifndef VMAR_MODELFSTC_SESSION_H
#define VMAR_MODELFSTC_SESSION_H
#include "vmar_modelfstc/model.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct mf_session mf_session;
/* Sesión inmutable. Las capacidades se expresan en elementos double. */
mf_status mf_session_open(const char *json_path, mf_session **out);
mf_status mf_session_open_ex(const char *json_path, mf_session **out, mf_error_info *error);
/* Prestado hasta cerrar la sesión. */
const mf_compiled *mf_session_compiled(const mf_session *session);
mf_status mf_session_entity_index(const mf_session *session, const char *id, size_t *index);
void mf_session_close(mf_session *session);
mf_status mf_session_shape(const mf_session *session, size_t *states, size_t *entities);
mf_status mf_session_initial(const mf_session *session, double *out, size_t capacity);
mf_status mf_session_field(const mf_session *session, const double *state, size_t states,
    const double *external, size_t entities, double *out, size_t capacity);
const char *mf_status_name(mf_status status);
#ifdef __cplusplus
}
#endif
#endif
