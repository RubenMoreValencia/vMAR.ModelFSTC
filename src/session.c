#include "vmar_modelfstc/session.h"
#include "vmar_modelfstc/import.h"
#include "vmar_modelfstc/delay.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct mf_session { mf_compiled *compiled; };
mf_status mf_session_open_ex(const char *path,mf_session **out,mf_error_info *error)
{
    if (error) memset(error,0,sizeof(*error));
    if (!out) return MF_ERR_ARGUMENT;
    *out=NULL;
    if (!path) return MF_ERR_ARGUMENT;
    FILE *f=fopen(path,"rb");
    if (!f) {
        if (error) { error->status=MF_ERR_IO; snprintf(error->message,sizeof(error->message),"No se pudo abrir el archivo"); }
        return MF_ERR_IO;
    }
    mf_model *m=NULL;
    mf_status st=mf_import_json_ex(f,&m,error);
    if (fclose(f)!=0 && st==MF_OK) st=MF_ERR_IO;
    mf_session *s=NULL;
    if (st==MF_OK) {
        s=calloc(1,sizeof(*s));
        if (!s) st=MF_ERR_MEMORY;
        else st=mf_compile(m,&s->compiled);
    }
    mf_model_destroy(m);
    if (st!=MF_OK) {
        if (error && error->status==MF_OK) {
            error->status=st;
            snprintf(error->message,sizeof(error->message),"No se pudo completar la apertura");
        }
        if (s) { mf_compiled_destroy(s->compiled); free(s); } return st;
    }
    *out=s; return MF_OK;
}
mf_status mf_session_open(const char *path,mf_session **out)
{ return mf_session_open_ex(path,out,NULL); }
const mf_compiled *mf_session_compiled(const mf_session *s)
{ return s?s->compiled:NULL; }
mf_status mf_session_entity_index(const mf_session *s,const char *id,size_t *index)
{
    if (!s || !id || !index) return MF_ERR_ARGUMENT;
    for (size_t i=0;i<mf_compiled_entity_count(s->compiled);++i) {
        const mf_entity_spec *e=mf_compiled_entity_at(s->compiled,i);
        if (e && !strcmp(e->id,id)) { *index=i; return MF_OK; }
    }
    return MF_ERR_REFERENCE;
}
void mf_session_close(mf_session *s)
{
    if (s) { mf_compiled_destroy(s->compiled); free(s); }
}
mf_status mf_session_shape(const mf_session *s,size_t *n,size_t *e)
{ return s?mf_dynamic_shape(s->compiled,n,e):MF_ERR_ARGUMENT; }
mf_status mf_session_initial(const mf_session *s,double *out,size_t n)
{ return s?mf_dynamic_initial(s->compiled,out,n):MF_ERR_ARGUMENT; }
mf_status mf_session_field(const mf_session *s,const double *x,size_t n,
    const double *u,size_t e,double *out,size_t cap)
{ return s?mf_dynamic_field(s->compiled,x,n,u,e,out,cap):MF_ERR_ARGUMENT; }
const char *mf_status_name(mf_status s)
{
    switch (s) {
    case MF_OK: return "OK";
    case MF_ERR_ARGUMENT: return "ARGUMENT";
    case MF_ERR_DUPLICATE: return "DUPLICATE";
    case MF_ERR_REFERENCE: return "REFERENCE";
    case MF_ERR_UNIT: return "UNIT";
    case MF_ERR_EXPRESSION: return "EXPRESSION";
    case MF_ERR_CYCLE: return "CYCLE";
    case MF_ERR_DOMAIN: return "DOMAIN";
    case MF_ERR_MEMORY: return "MEMORY";
    case MF_ERR_UNSUPPORTED: return "UNSUPPORTED";
    case MF_ERR_IO: return "IO";
    }
    return "UNKNOWN";
}
