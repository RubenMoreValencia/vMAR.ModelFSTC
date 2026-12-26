#include "vmar_modelfstc/viewer.h"
#include <locale.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "viewer_template.h"

/* JSON dentro de script: escapar también <, > y & evita cerrar el elemento. */
static int quoted(FILE *f, const char *s)
{
    if (!s) return fputs("null",f)>=0;
    if (fputc('"',f)==EOF) return 0;
    for (const unsigned char *p=(const unsigned char *)s; *p; ++p) {
        if (*p<32 || *p=='<' || *p=='>' || *p=='&' || *p=='"' || *p=='\\') {
            if (fprintf(f,"\\u%04x",(unsigned)*p)<0) return 0;
        } else if (fputc(*p,f)==EOF) return 0;
    }
    return fputc('"',f)!=EOF;
}

static int number(FILE *f, double v)
{
    char buf[64];
    int n=snprintf(buf,sizeof buf,"%.17g",v);
    if (n<0 || (size_t)n>=sizeof buf) return 0;
    /* snprintf usa el separador decimal del locale activo. */
    const char *decimal=localeconv()->decimal_point;
    if (decimal && strcmp(decimal,".")!=0 && *decimal) {
        char *at=strstr(buf,decimal);
        if (at) {
            size_t len=strlen(decimal);
            *at='.';
            memmove(at+1,at+len,strlen(at+len)+1);
        }
    }
    return fputs(buf,f)>=0;
}

static mf_status validate(const mf_compiled *m,const mf_viewer_series *s,size_t count)
{
    if (!m || !s || !count) return MF_ERR_ARGUMENT;
    size_t entities=mf_compiled_entity_count(m);
    if (!entities) return MF_ERR_ARGUMENT;
    for (size_t k=0;k<count;++k) {
        const mf_viewer_series *a=&s[k];
        if (!a->name || !a->times || !a->values || !a->rows ||
            a->entities!=entities || a->rows>SIZE_MAX/entities) return MF_ERR_ARGUMENT;
        for (size_t i=0;i<a->rows;++i)
            if (!isfinite(a->times[i]) || (i && a->times[i]<=a->times[i-1]))
                return MF_ERR_ARGUMENT;
        for (size_t i=0;i<a->rows*entities;++i)
            if (!isfinite(a->values[i])) return MF_ERR_DOMAIN;
    }
    return MF_OK;
}

mf_status mf_export_viewer(const mf_compiled *m,const mf_viewer_series *s,
                           size_t count,FILE *f)
{
    if (!f) return MF_ERR_ARGUMENT;
    mf_status st=validate(m,s,count);
    if (st!=MF_OK) return st;
#define PUT(x) do { if (fputs((x),f)<0) return MF_ERR_IO; } while (0)
#define QUOTE(x) do { if (!quoted(f,(x))) return MF_ERR_IO; } while (0)
#define NUM(x) do { if (!number(f,(x))) return MF_ERR_IO; } while (0)
    for (size_t i=0;viewer_before[i];++i) PUT(viewer_before[i]);
    PUT("{\"entities\":[");
    size_t n=mf_compiled_entity_count(m);
    for (size_t i=0;i<n;++i) {
        const mf_entity_spec *e=mf_compiled_entity_at(m,i);
        if (!e) return MF_ERR_ARGUMENT;
        if (i) PUT(",");
        PUT("{\"id\":"); QUOTE(e->id);
        PUT(",\"label\":"); QUOTE(e->label ? e->label : e->id);
        PUT(",\"unit\":"); QUOTE(e->unit_id ? e->unit_id : "");
        PUT(",\"kind\":"); NUM((double)e->kind);
        const char *origin=NULL,*destination=NULL;
        if (e->kind==MF_FLOW) {
            st=mf_compiled_flow_ends(m,e->id,&origin,&destination);
            if (st!=MF_OK) return st;
        }
        PUT(",\"origin\":"); QUOTE(origin);
        PUT(",\"destination\":"); QUOTE(destination); PUT("}");
    }
    PUT("],\"series\":[");
    for (size_t k=0;k<count;++k) {
        if (k) PUT(",");
        PUT("{\"name\":"); QUOTE(s[k].name); PUT(",\"times\":[");
        for (size_t i=0;i<s[k].rows;++i) { if (i) PUT(","); NUM(s[k].times[i]); }
        PUT("],\"values\":[");
        for (size_t i=0;i<s[k].rows;++i) {
            if (i) PUT(",");
            PUT("[");
            for (size_t j=0;j<n;++j) { if (j) PUT(","); NUM(s[k].values[i*n+j]); }
            PUT("]");
        }
        PUT("]}");
    }
    PUT("]}");
    for (size_t i=0;viewer_after[i];++i) PUT(viewer_after[i]);
#undef PUT
#undef QUOTE
#undef NUM
    return ferror(f) ? MF_ERR_IO : MF_OK;
}

mf_status mf_viewer_write_path(const mf_compiled *m,const mf_viewer_series *s,
                              size_t count,const char *path)
{
    if (!path || !*path) return MF_ERR_ARGUMENT;
    mf_status st=validate(m,s,count);
    if (st!=MF_OK) return st;
    FILE *f=fopen(path,"wb");
    if (!f) return MF_ERR_IO;
    st=mf_export_viewer(m,s,count,f);
    if (fclose(f)!=0 && st==MF_OK) st=MF_ERR_IO;
    return st;
}
