#include "vmar_modelfstc/xmile.h"
#include <expat.h>
#include <ctype.h>
#include <locale.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define XMAX 1024
#define TEXTMAX 8192
#define XMLMAX (1024u*1024u)
#define NS "http://docs.oasis-open.org/xmile/ns/XMILE/v1.0|"

typedef struct {
    char *id,*eq,*unit;
    mf_kind kind;
    char **in,**out;
    size_t ni,no;
} item;
typedef struct {
    XML_Parser parser;
    item items[XMAX];
    size_t count, depth, used;
    int stack[8], failed, root_seen, model_seen, vars_seen;
    char *name;
    char text[TEXTMAX];
    mf_xmile_sim_specs specs;
    unsigned spec_fields;
    int reciprocal, header_seen;
} context;
enum { ROOT=1, MODEL, VARS, STOCK, FLOW, AUX, EQ, UNIT, IN, OUT,
       SIM, START, STOP, DT, HEADER, HEADER_TEXT };
static char *dupstr(const char *s)
{
    size_t n=strlen(s)+1;
    char *p=malloc(n); if (p) memcpy(p,s,n); return p;
}
static void stop(context *c)
{
    c->failed=1; XML_StopParser(c->parser,XML_FALSE);
}
static const char *attribute(const XML_Char **a,const char *key)
{
    for (;*a;a+=2) if (!strcmp(a[0],key)) return a[1];
    return NULL;
}
static int attrs(const XML_Char **a,const char *key)
{
    size_t n=0;
    for (;*a;a+=2) { if (!key || strcmp(a[0],key)) return 0; ++n; }
    return key?n==1:n==0;
}
static void XMLCALL start(void *data,const XML_Char *name,const XML_Char **a)
{
    context *c=data;
    if (c->depth>=8 || strncmp(name,NS,strlen(NS))) { stop(c); return; }
    const char *tag=name+strlen(NS);
    int parent=c->depth?c->stack[c->depth-1]:0, k=0;
    if (!parent && !strcmp(tag,"xmile") && !c->root_seen) {
        const char *v=attribute(a,"version");
        if (!attrs(a,"version") || !v || strcmp(v,"1.0")) { stop(c); return; }
        c->root_seen=1; k=ROOT;
    } else if (parent==ROOT && !strcmp(tag,"header") && !c->header_seen && !c->model_seen) {
        if (!attrs(a,NULL)) { stop(c); return; }
        c->header_seen=1;k=HEADER;
    } else if (parent==HEADER && (!strcmp(tag,"name") || !strcmp(tag,"vendor") ||
               !strcmp(tag,"product") || !strcmp(tag,"uuid"))) {
        if (strcmp(tag,"product") && !attrs(a,NULL)) { stop(c); return; }
        k=HEADER_TEXT;
    } else if (parent==ROOT && !strcmp(tag,"sim_specs") && !c->specs.present && !c->model_seen) {
        const char *method=attribute(a,"method"),*unit=attribute(a,"time_units");
        for (const XML_Char **p=a;*p;p+=2)
            if (strcmp(p[0],"method") && strcmp(p[0],"time_units")) { stop(c);return; }
        if (!method || !unit || (strcmp(method,"Euler") && strcmp(method,"RK4")) ||
            !*unit || strlen(unit)>=sizeof c->specs.time_units) { stop(c);return; }
        strcpy(c->specs.method,method);strcpy(c->specs.time_units,unit);
        c->specs.present=1;k=SIM;
    } else if (parent==SIM && (!strcmp(tag,"start") || !strcmp(tag,"stop") || !strcmp(tag,"dt"))) {
        k=!strcmp(tag,"start")?START:!strcmp(tag,"stop")?STOP:DT;
        if (c->spec_fields & (1u<<k)) { stop(c);return; }
        if (k==DT && *a) {
            const char *r=attribute(a,"reciprocal");
            if (!attrs(a,"reciprocal") || !r || (strcmp(r,"true") && strcmp(r,"false"))) {
                stop(c);return;
            }
            c->reciprocal=!strcmp(r,"true");
        } else if (!attrs(a,NULL)) { stop(c);return; }
        c->spec_fields|=1u<<k;
    } else if (parent==ROOT && !strcmp(tag,"model") && !c->model_seen) {
        const char *v=attribute(a,"name");
        if (!attrs(a,"name") || !v || !*v || !(c->name=dupstr(v))) { stop(c); return; }
        c->model_seen=1; k=MODEL;
    } else if (parent==MODEL && !strcmp(tag,"variables") && !c->vars_seen) {
        if (!attrs(a,NULL)) { stop(c); return; }
        c->vars_seen=1; k=VARS;
    } else if (parent==VARS && (!strcmp(tag,"stock") || !strcmp(tag,"flow") || !strcmp(tag,"aux"))) {
        const char *v=attribute(a,"name");
        if (!attrs(a,"name") || !v || !*v || c->count==XMAX) { stop(c); return; }
        item *it=&c->items[c->count++];
        it->id=dupstr(v);
        if (!it->id) { stop(c); return; }
        k=!strcmp(tag,"stock")?STOCK:!strcmp(tag,"flow")?FLOW:AUX;
        it->kind=k==STOCK?MF_STOCK:k==FLOW?MF_FLOW:MF_AUX;
    } else if ((parent==STOCK || parent==FLOW || parent==AUX) && attrs(a,NULL)) {
        if (!strcmp(tag,"eqn")) k=EQ;
        else if (!strcmp(tag,"units")) k=UNIT;
        else if (parent==STOCK && !strcmp(tag,"inflow")) k=IN;
        else if (parent==STOCK && !strcmp(tag,"outflow")) k=OUT;
    }
    if (!k) { stop(c); return; }
    c->stack[c->depth++]=k; c->used=0; c->text[0]=0;
}
static void XMLCALL chars(void *data,const XML_Char *s,int len)
{
    context *c=data;
    int k=c->depth?c->stack[c->depth-1]:0;
    if (k==EQ || k==UNIT || k==IN || k==OUT || k==START || k==STOP || k==DT || k==HEADER_TEXT) {
        if (len<0 || (size_t)len>=TEXTMAX-c->used || memchr(s,0,(size_t)len)) { stop(c); return; }
        memcpy(c->text+c->used,s,(size_t)len); c->used+=(size_t)len; c->text[c->used]=0;
    } else for (int i=0;i<len;++i)
        if (s[i]!=' ' && s[i]!='\n' && s[i]!='\r' && s[i]!='\t') { stop(c); return; }
}
static int numeric(const char *s,double *x);
static void XMLCALL end(void *data,const XML_Char *name)
{
    (void)name;
    context *c=data;
    if (!c->depth) { stop(c); return; }
    int k=c->stack[--c->depth];
    if (k==START || k==STOP || k==DT) {
        double v=0;
        if (!numeric(c->text,&v)) { stop(c);return; }
        if (k==START) c->specs.start=v;
        if (k==STOP) c->specs.stop=v;
        if (k==DT) {
            if (v<=0) { stop(c);return; }
            c->specs.dt=c->reciprocal?1./v:v;
            if (!isfinite(c->specs.dt) || c->specs.dt<=0) { stop(c);return; }
        }
        return;
    }
    if (k==EQ || k==UNIT || k==IN || k==OUT) {
        size_t first=0;
        while (first<c->used && isspace((unsigned char)c->text[first])) ++first;
        while (c->used>first && isspace((unsigned char)c->text[c->used-1])) --c->used;
        c->text[c->used]=0;
        if (first) { memmove(c->text,c->text+first,c->used-first+1);c->used-=first; }
        item *it=&c->items[c->count-1];
        if (!c->used) { stop(c); return; }
        char *v=dupstr(c->text);
        if (!v) { stop(c); return; }
        if (k==EQ || k==UNIT) {
            char **slot=k==EQ?&it->eq:&it->unit;
            if (*slot) { free(v); stop(c); return; }
            *slot=v;
        } else {
            char ***slot=k==IN?&it->in:&it->out;
            size_t *n=k==IN?&it->ni:&it->no;
            char **p=realloc(*slot,(*n+1)*sizeof(*p));
            if (!p) { free(v); stop(c); return; }
            *slot=p; p[(*n)++]=v;
        }
    }
}
static void XMLCALL doctype(void *data,const XML_Char *a,const XML_Char *b,
                            const XML_Char *d,int internal)
{
    (void)a; (void)b; (void)d; (void)internal; stop(data);
}
static int numeric(const char *s,double *x)
{
    if (!s || !*s) return 0;
    /* Decimal XML con punto. strtod utiliza el separador del proceso. */
    const char *decimal=localeconv()->decimal_point;
    if (!decimal || !*decimal) return 0;
    size_t n=strlen(s),d=strlen(decimal);
    char *buf=malloc(n*(d+1)+1);
    if (!buf) return 0;
    size_t j=0;
    for (size_t i=0;i<n;++i) {
        if (s[i]=='.') { memcpy(buf+j,decimal,d); j+=d; }
        else buf[j++]=s[i];
    }
    buf[j]=0; char *endp=NULL;
    double v=strtod(buf,&endp);
    int consumed=endp!=buf;
    while (*endp && isspace((unsigned char)*endp)) ++endp;
    int ok=consumed && *endp==0 && isfinite(v);
    free(buf); if (ok) *x=v; return ok;
}
static mf_status construct(context *c,mf_model **out)
{
    if (!c->root_seen || !c->model_seen || !c->vars_seen || !c->count) return MF_ERR_EXPRESSION;
    if (c->specs.present &&
        (c->spec_fields!=((1u<<START)|(1u<<STOP)|(1u<<DT)) || c->specs.stop<=c->specs.start))
        return MF_ERR_EXPRESSION;
    mf_model *m=NULL;
    mf_status st=mf_model_create(c->name,&m);
    if (st!=MF_OK) return st;
    for (size_t i=0;i<c->count;++i) {
        item *it=&c->items[i]; double v=0;
        if (!it->eq || !it->unit) { st=MF_ERR_EXPRESSION; goto done; }
        if (it->kind==MF_AUX && numeric(it->eq,&v)) it->kind=MF_CONSTANT;
        mf_entity_spec spec={it->id,it->id,it->unit,NULL,it->kind};
        st=mf_add_entity(m,&spec);
        if (st!=MF_OK) goto done;
        if (it->kind==MF_STOCK || it->kind==MF_CONSTANT) {
            if (!numeric(it->eq,&v)) { st=MF_ERR_EXPRESSION; goto done; }
            st=mf_set_initial(m,it->id,v);
        } else st=mf_set_expression(m,it->id,it->eq);
        if (st!=MF_OK) goto done;
    }
    /* Cada referencia de stock debe identificar un flow y cada extremo ser único. */
    for (size_t i=0;i<c->count;++i) {
        item *stock=&c->items[i];
        for (size_t j=0;j<stock->ni+stock->no;++j) {
            const char *id=j<stock->ni?stock->in[j]:stock->out[j-stock->ni];
            size_t k=0;
            while (k<c->count && strcmp(c->items[k].id,id)) ++k;
            if (k==c->count || c->items[k].kind!=MF_FLOW) { st=MF_ERR_REFERENCE; goto done; }
        }
    }
    for (size_t i=0;i<c->count;++i) if (c->items[i].kind==MF_FLOW) {
        const char *origin=NULL,*dest=NULL,*id=c->items[i].id;
        for (size_t j=0;j<c->count;++j) {
            item *s=&c->items[j];
            for (size_t k=0;k<s->ni;++k) if (!strcmp(s->in[k],id)) {
                if (dest) { st=MF_ERR_REFERENCE; goto done; } dest=s->id;
            }
            for (size_t k=0;k<s->no;++k) if (!strcmp(s->out[k],id)) {
                if (origin) { st=MF_ERR_REFERENCE; goto done; } origin=s->id;
            }
        }
        mf_flow_spec f={id,origin,dest,0};
        st=mf_bind_flow(m,&f);
        if (st!=MF_OK) goto done;
    }
    st=mf_validate(m);
done:
    if (st!=MF_OK) mf_model_destroy(m);
    else *out=m;
    return st;
}
mf_status mf_import_xmile(FILE *stream,mf_model **out)
{
    return mf_import_xmile_ex(stream,out,NULL);
}
mf_status mf_import_xmile_ex(FILE *stream,mf_model **out,mf_xmile_sim_specs *specs)
{
    if (specs) memset(specs,0,sizeof(*specs));
    if (!out) return MF_ERR_ARGUMENT;
    *out=NULL;
    if (!stream) return MF_ERR_ARGUMENT;
    char *buf=malloc(XMLMAX+1);
    context *c=calloc(1,sizeof(*c));
    if (!buf || !c) { free(buf); free(c); return MF_ERR_MEMORY; }
    size_t n=fread(buf,1,XMLMAX+1,stream);
    mf_status st=MF_ERR_EXPRESSION;
    if (ferror(stream)) st=MF_ERR_IO;
    else if (n>XMLMAX) st=MF_ERR_DOMAIN;
    else {
        c->parser=XML_ParserCreateNS(NULL,'|');
        if (!c->parser) st=MF_ERR_MEMORY;
        else {
            XML_SetUserData(c->parser,c);
            XML_SetElementHandler(c->parser,start,end);
            XML_SetCharacterDataHandler(c->parser,chars);
            XML_SetStartDoctypeDeclHandler(c->parser,doctype);
            if (XML_Parse(c->parser,buf,(int)n,XML_TRUE)==XML_STATUS_OK && !c->failed)
                st=construct(c,out);
            XML_ParserFree(c->parser);
        }
    }
    for (size_t i=0;i<c->count;++i) {
        item *it=&c->items[i];
        free(it->id); free(it->eq); free(it->unit);
        for (size_t j=0;j<it->ni;++j) free(it->in[j]);
        for (size_t j=0;j<it->no;++j) free(it->out[j]);
        free(it->in); free(it->out);
    }
    if (st==MF_OK && specs) *specs=c->specs;
    free(c->name); free(c); free(buf); return st;
}
