#include <R.h>
#include <Rinternals.h>
#include <R_ext/Rdynload.h>
#include "vmar_modelfstc/session.h"
#include <stdint.h>

static SEXP tag(void) { return Rf_install("vmar_modelfstc_session"); }
static mf_session *get_session(SEXP ptr)
{
    if (TYPEOF(ptr)!=EXTPTRSXP || R_ExternalPtrTag(ptr)!=tag() || !R_ExternalPtrAddr(ptr))
        Rf_error("Sesion vMAR.ModelFSTC cerrada o invalida");
    return R_ExternalPtrAddr(ptr);
}
static void finalize(SEXP ptr)
{
    mf_session *s=R_ExternalPtrAddr(ptr);
    if (s) { mf_session_close(s); R_ClearExternalPtr(ptr); }
}
static void check(mf_status st)
{
    if (st!=MF_OK) Rf_error("vMAR.ModelFSTC: %s",mf_status_name(st));
}
static SEXP open_model(SEXP path)
{
    if (TYPEOF(path)!=STRSXP || XLENGTH(path)!=1 || STRING_ELT(path,0)==NA_STRING)
        Rf_error("Se requiere una ruta");
    SEXP ptr=PROTECT(R_MakeExternalPtr(NULL,tag(),R_NilValue));
    R_RegisterCFinalizerEx(ptr,finalize,TRUE);
    mf_session *s=NULL;
    check(mf_session_open(Rf_translateCharUTF8(STRING_ELT(path,0)),&s));
    R_SetExternalPtrAddr(ptr,s);
    UNPROTECT(1); return ptr;
}
static SEXP close_model(SEXP ptr)
{
    if (TYPEOF(ptr)!=EXTPTRSXP || R_ExternalPtrTag(ptr)!=tag()) Rf_error("Puntero invalido");
    finalize(ptr); return R_NilValue;
}
static SEXP shape_model(SEXP ptr)
{
    size_t n=0,e=0; check(mf_session_shape(get_session(ptr),&n,&e));
    SEXP result=PROTECT(Rf_allocVector(REALSXP,2));
    REAL(result)[0]=(double)n; REAL(result)[1]=(double)e;
    UNPROTECT(1); return result;
}
static SEXP initial_model(SEXP ptr)
{
    mf_session *s=get_session(ptr); size_t n=0,e=0;
    check(mf_session_shape(s,&n,&e));
    SEXP result=PROTECT(Rf_allocVector(REALSXP,(R_xlen_t)n));
    check(mf_session_initial(s,REAL(result),n));
    UNPROTECT(1); return result;
}
static SEXP field_model(SEXP ptr,SEXP state,SEXP external)
{
    mf_session *s=get_session(ptr); size_t n=0,e=0;
    check(mf_session_shape(s,&n,&e));
    if (TYPEOF(state)!=REALSXP || TYPEOF(external)!=REALSXP ||
        (uint64_t)XLENGTH(state)!=n || (uint64_t)XLENGTH(external)!=e)
        Rf_error("Se requieren vectores double con dimensiones exactas");
    SEXP result=PROTECT(Rf_allocVector(REALSXP,(R_xlen_t)n));
    check(mf_session_field(s,REAL(state),n,REAL(external),e,REAL(result),n));
    UNPROTECT(1); return result;
}
static const R_CallMethodDef methods[]={
    {"mf_r_open",(DL_FUNC)&open_model,1},
    {"mf_r_close",(DL_FUNC)&close_model,1},
    {"mf_r_shape",(DL_FUNC)&shape_model,1},
    {"mf_r_initial",(DL_FUNC)&initial_model,1},
    {"mf_r_field",(DL_FUNC)&field_model,3},
    {NULL,NULL,0}
};
void R_init_modelfstc_r(DllInfo *dll)
{
    R_registerRoutines(dll,NULL,methods,NULL,NULL);
    R_useDynamicSymbols(dll,FALSE);
}
