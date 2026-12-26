#include "vmar_modelfstc/family.h"
#include <stdlib.h>
#include <string.h>

static int ident(const char *s)
{
    if (!s || !*s) return 0;
    for (size_t i=0;s[i];++i) {
        unsigned char c=(unsigned char)s[i];
        if (!((c>='A' && c<='Z') || (c>='a' && c<='z') || c=='_' ||
              (i && c>='0' && c<='9'))) return 0;
    }
    return 1;
}

mf_status mf_family_expand(const char *base,const mf_dimension *dims,size_t rank,
    const char *expr,mf_family_emit emit,void *user)
{
    if (!ident(base) || !dims || !emit || !rank || rank>MF_FAMILY_MAX_RANK)
        return MF_ERR_ARGUMENT;
    size_t total=1, max_suffix=0;
    for (size_t d=0;d<rank;++d) {
        if (!ident(dims[d].name) || !dims[d].labels || !dims[d].count ||
            dims[d].count>MF_FAMILY_MAX_ELEMENTS/total) return MF_ERR_ARGUMENT;
        total*=dims[d].count;
        for (size_t j=0;j<d;++j)
            if (!strcmp(dims[j].name,dims[d].name)) return MF_ERR_DUPLICATE;
        size_t longest=0;
        for (size_t j=0;j<dims[d].count;++j) {
            const char *label=dims[d].labels[j];
            if (!ident(label) || label[strlen(label)-1]=='_' || label[0]=='_' || strstr(label,"__")) return MF_ERR_ARGUMENT;
            for (size_t k=0;k<j;++k)
                if (!strcmp(label,dims[d].labels[k])) return MF_ERR_DUPLICATE;
            size_t len=strlen(label);
            if (len>MF_FAMILY_ID_CAPACITY-3) return MF_ERR_ARGUMENT;
            if (len>longest) longest=len;
        }
        max_suffix+=2+longest;
        if (max_suffix>=MF_FAMILY_ID_CAPACITY) return MF_ERR_ARGUMENT;
    }
    if (base[strlen(base)-1]=='_' || strstr(base,"__") || strlen(base)+max_suffix>=MF_FAMILY_ID_CAPACITY)
        return MF_ERR_ARGUMENT;
    /* Validar las referencias antes de emitir cualquier elemento. */
    if (expr) {
        if (strlen(expr)>8192) return MF_ERR_ARGUMENT;
        for (const char *p=expr;*p;) {
            if (*p=='}') return MF_ERR_EXPRESSION;
            if (*p!='{') { ++p; continue; }
            const char *end=strchr(p+1,'}');
            if (!end || end==p+1 || (size_t)(end-p-1)+max_suffix>=MF_FAMILY_ID_CAPACITY)
                return MF_ERR_EXPRESSION;
            char ref[MF_FAMILY_ID_CAPACITY];
            memcpy(ref,p+1,(size_t)(end-p-1));ref[end-p-1]=0;
            if (!ident(ref) || strstr(ref,"__")) return MF_ERR_EXPRESSION;
            p=end+1;
        }
    }
    size_t capacity=expr ? strlen(expr)*(max_suffix+1)+1 : 0;
    char *expanded=capacity ? malloc(capacity) : NULL;
    if (capacity && !expanded) return MF_ERR_MEMORY;
    for (size_t ordinal=0;ordinal<total;++ordinal) {
        size_t ix[MF_FAMILY_MAX_RANK]={0}, rem=ordinal;
        for (size_t d=rank;d>0;--d) { ix[d-1]=rem%dims[d-1].count; rem/=dims[d-1].count; }
        char suffix[MF_FAMILY_ID_CAPACITY]="", id[MF_FAMILY_ID_CAPACITY];
        for (size_t d=0;d<rank;++d) {
            strcat(suffix,"__");strcat(suffix,dims[d].labels[ix[d]]);
        }
        strcpy(id,base);strcat(id,suffix);
        if (expr) {
            char *out=expanded;
            for (const char *p=expr;*p;) {
                if (*p!='{') { *out++=*p++; continue; }
                const char *end=strchr(p+1,'}');
                size_t len=(size_t)(end-p-1);
                memcpy(out,p+1,len);out+=len;
                len=strlen(suffix);memcpy(out,suffix,len);out+=len;
                p=end+1;
            }
            *out=0;
        }
        mf_status st=emit(id,expr?expanded:NULL,ix,rank,ordinal,user);
        if (st!=MF_OK) { free(expanded);return st; }
    }
    free(expanded);return MF_OK;
}
