#include "vmar_modelfstc/import.h"
#include "vmar_modelfstc/family.h"
#include "vmar_modelfstc/delay.h"
#include "vmar_modelfstc/causal.h"
#include <ctype.h>
#include <errno.h>
#include <locale.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BYTES (1024u*1024u)
#define MAX_NODES 65536u
#define MAX_DEPTH 32

typedef struct node {
    char type;
    char *key, *value;
    struct node *child, *next;
} node;
typedef struct {
    const unsigned char *p, *end;
    size_t nodes;
    mf_status error;
} reader;

static void destroy(node *n)
{
    while (n) {
        node *next=n->next;
        destroy(n->child); free(n->key); free(n->value); free(n); n=next;
    }
}
static void space(reader *r)
{
    while (r->p<r->end && (*r->p==' ' || *r->p=='\n' || *r->p=='\r' || *r->p=='\t')) ++r->p;
}
static int hex4(reader *r, unsigned *v)
{
    unsigned x=0;
    for (int i=0;i<4;++i) {
        if (r->p==r->end) return 0;
        unsigned c=*r->p++, d;
        if (c>='0' && c<='9') d=c-'0';
        else if (c>='a' && c<='f') d=c-'a'+10;
        else if (c>='A' && c<='F') d=c-'A'+10;
        else return 0;
        x=x*16+d;
    }
    *v=x; return 1;
}
/* Strings are allocated to the remaining input size. Escapes never expand. */
static char *string(reader *r)
{
    if (r->p==r->end || *r->p++!='"') return NULL;
    const unsigned char *q=r->p;
    while (q<r->end && *q!='"') {
        if (*q=='\\' && q+1<r->end) ++q;
        ++q;
    }
    char *s=malloc((size_t)(q-r->p)+1);
    if (!s) { r->error=MF_ERR_MEMORY; return NULL; }
    size_t n=0;
    while (r->p<r->end) {
        unsigned c=*r->p++;
        if (c=='"') { s[n]=0; return s; }
        if (c<32) break;
        if (c!='\\') { s[n++]=(char)c; continue; }
        if (r->p==r->end) break;
        c=*r->p++;
        if (c=='"' || c=='\\' || c=='/') s[n++]=(char)c;
        else if (c=='b') s[n++]='\b';
        else if (c=='f') s[n++]='\f';
        else if (c=='n') s[n++]='\n';
        else if (c=='r') s[n++]='\r';
        else if (c=='t') s[n++]='\t';
        else if (c=='u') {
            unsigned u;
            if (!hex4(r,&u) || !u) break; /* C strings cannot contain NUL */
            if (u>=0xd800 && u<=0xdbff) {
                unsigned low;
                if (r->end-r->p<2 || r->p[0]!='\\' || r->p[1]!='u') break;
                r->p+=2;
                if (!hex4(r,&low) || low<0xdc00 || low>0xdfff) break;
                u=0x10000+((u-0xd800)<<10)+(low-0xdc00);
            } else if (u>=0xdc00 && u<=0xdfff) break;
            if (u<0x80) s[n++]=(char)u;
            else if (u<0x800) {
                s[n++]=(char)(0xc0|(u>>6)); s[n++]=(char)(0x80|(u&63));
            } else if (u<0x10000) {
                s[n++]=(char)(0xe0|(u>>12)); s[n++]=(char)(0x80|((u>>6)&63));
                s[n++]=(char)(0x80|(u&63));
            } else {
                s[n++]=(char)(0xf0|(u>>18)); s[n++]=(char)(0x80|((u>>12)&63));
                s[n++]=(char)(0x80|((u>>6)&63)); s[n++]=(char)(0x80|(u&63));
            }
        } else break;
    }
    free(s); return NULL;
}
static int digit(reader *r) { return r->p<r->end && *r->p>='0' && *r->p<='9'; }
static node *parse(reader *r,int depth)
{
    space(r);
    if (depth>MAX_DEPTH || r->nodes>=MAX_NODES || r->p==r->end) return NULL;
    node *n=calloc(1,sizeof(*n));
    if (!n) { r->error=MF_ERR_MEMORY; return NULL; }
    ++r->nodes;
    unsigned c=*r->p;
    if (c=='{' || c=='[') {
        n->type=(char)*r->p++;
        unsigned close=c=='{'?'}':']';
        node **tail=&n->child;
        space(r);
        if (r->p<r->end && *r->p==close) { ++r->p; return n; }
        while (r->p<r->end) {
            char *key=NULL;
            if (c=='{') {
                space(r); key=string(r);
                if (!key) goto bad;
                for (node *t=n->child;t;t=t->next)
                    if (!strcmp(t->key,key)) { free(key); goto bad; }
                space(r);
                if (r->p==r->end || *r->p++!=':') { free(key); goto bad; }
            }
            node *v=parse(r,depth+1);
            if (!v) { free(key); goto bad; }
            v->key=key; *tail=v; tail=&v->next;
            space(r);
            if (r->p==r->end) goto bad;
            if (*r->p==close) { ++r->p; return n; }
            if (*r->p++!=',') goto bad;
        }
    } else if (c=='"') {
        n->type='s'; n->value=string(r);
        if (n->value) return n;
    } else if (c=='-' || (c>='0' && c<='9')) {
        const unsigned char *start=r->p;
        if (*r->p=='-') ++r->p;
        if (!digit(r)) goto bad;
        if (*r->p=='0') ++r->p;
        else while (digit(r)) ++r->p;
        if (r->p<r->end && *r->p=='.') {
            ++r->p; if (!digit(r)) goto bad;
            while (digit(r)) ++r->p;
        }
        if (r->p<r->end && (*r->p=='e' || *r->p=='E')) {
            ++r->p;
            if (r->p<r->end && (*r->p=='+' || *r->p=='-')) ++r->p;
            if (!digit(r)) goto bad;
            while (digit(r)) ++r->p;
        }
        size_t len=(size_t)(r->p-start);
        n->value=malloc(len+1);
        if (!n->value) { r->error=MF_ERR_MEMORY; goto bad; }
        memcpy(n->value,start,len); n->value[len]=0; n->type='n'; return n;
    } else {
        const char *word=c=='t'?"true":c=='f'?"false":c=='n'?"null":NULL;
        if (word && (size_t)(r->end-r->p)>=strlen(word) &&
            !memcmp(r->p,word,strlen(word))) {
            r->p+=strlen(word); n->type=(char)c; return n;
        }
    }
bad:
    destroy(n); return NULL;
}
static const node *field(const node *n,const char *key)
{
    if (!n || n->type!='{') return NULL;
    for (const node *v=n->child;v;v=v->next) if (!strcmp(v->key,key)) return v;
    return NULL;
}
static const char *str(const node *n) { return n && n->type=='s'?n->value:NULL; }
/* JSON null and number use distinct tags. */
static int string_or_null(const node *n) { return n && (n->type=='s' || (n->type=='n' && !n->value)); }
static int number(const node *n,double *out)
{
    if (!n || n->type!='n' || !n->value) return 0;
    const char *decimal=localeconv()->decimal_point;
    size_t d=decimal?strlen(decimal):0, len=strlen(n->value);
    if (!d) return 0;
    const char *dot=strchr(n->value,'.');
    char *buf=malloc(len+d+1);
    if (!buf) return 0;
    if (dot) {
        size_t pre=(size_t)(dot-n->value);
        memcpy(buf,n->value,pre); memcpy(buf+pre,decimal,d);
        strcpy(buf+pre+d,dot+1);
    } else strcpy(buf,n->value);
    errno=0; char *end=NULL; double x=strtod(buf,&end);
    int ok=end && *end==0 && isfinite(x) && (errno!=ERANGE || x!=0.0);
    free(buf); if (ok) *out=x; return ok;
}
static int kind(const char *s,mf_kind *k)
{
    const char *names[]={"stock","flow","aux","constant","input","delay"};
    if (s) for (size_t i=0;i<6;++i) if (!strcmp(s,names[i])) { *k=(mf_kind)i; return 1; }
    return 0;
}
static int sign_value(const char *s,mf_sign *sign)
{
    const char *names[]={"unknown","positive","negative","conditional","local_zero"};
    if (s) for (size_t i=0;i<5;++i) if (!strcmp(s,names[i])) { *sign=(mf_sign)i; return 1; }
    return 0;
}
static int keys_allowed(const node *n,const char *const *keys,size_t count)
{
    if (!n || n->type!='{') return 0;
    for (const node *v=n->child;v;v=v->next) {
        size_t i=0;
        while (i<count && strcmp(v->key,keys[i])) ++i;
        if (i==count) return 0;
    }
    return 1;
}
#define FIELD(n,k) field((n),(k))
#define STR(n,k) str(FIELD((n),(k)))
static void describe(mf_error_info *e,mf_status status,const char *id,const char *field,const char *message)
{
    if (!e) return;
    e->status=status;
    snprintf(e->entity_id,sizeof(e->entity_id),"%s",id?id:"");
    snprintf(e->field,sizeof(e->field),"%s",field?field:"");
    snprintf(e->message,sizeof(e->message),"%s",message?message:"");
}
/* Perfil H02. Todas las familias comparten las dimensiones declaradas. */
typedef struct {
    mf_model *model;
    const node *entity;
    mf_kind kind;
    int phase;
    const char *base;
    const mf_dimension *dims;
} family_context;

static mf_status family_end(const char *raw,const char *suffix,char *out,const char **result)
{
    *result=NULL;
    if (!raw) return MF_OK;
    size_t n=strlen(raw);
    if (raw[0]=='{' && n>2 && raw[n-1]=='}') {
        if (n-2+strlen(suffix)>=MF_FAMILY_ID_CAPACITY) return MF_ERR_ARGUMENT;
        memcpy(out,raw+1,n-2);out[n-2]=0;strcat(out,suffix);
    } else {
        if (strchr(raw,'{') || strchr(raw,'}')) return MF_ERR_EXPRESSION;
        if (n>=MF_FAMILY_ID_CAPACITY) return MF_ERR_ARGUMENT;
        strcpy(out,raw);
    }
    *result=out;return MF_OK;
}

static mf_status family_emit(const char *id,const char *expr,const size_t *ix,
    size_t rank,size_t ordinal,void *user)
{

    family_context *c=user;
    const node *e=c->entity;
    if (!c->phase) {
        mf_entity_spec spec={id,STR(e,"label"),STR(e,"unit"),"familia H02",c->kind};
        mf_status st=mf_add_entity(c->model,&spec);
        double initial;
        if (st==MF_OK && rank)
            st=mf_set_family_member(c->model,id,c->base,c->dims,ix,rank,ordinal);
        if (st==MF_OK && number(FIELD(e,"initial"),&initial))
            st=mf_set_initial(c->model,id,initial);
        if (st==MF_OK && expr) st=mf_set_expression(c->model,id,expr);
        return st;
    }
    if (c->kind!=MF_FLOW) return MF_OK;
    const char *suffix=id+strlen(c->base), *origin=NULL,*destination=NULL;
    char a[MF_FAMILY_ID_CAPACITY],b[MF_FAMILY_ID_CAPACITY];
    mf_status st=family_end(STR(e,"origin"),suffix,a,&origin);
    if (st==MF_OK) st=family_end(STR(e,"destination"),suffix,b,&destination);
    if (st!=MF_OK) return st;
    mf_flow_spec flow={id,origin,destination,0};
    return mf_bind_flow(c->model,&flow);
}

static mf_status build_family(const node *root,mf_model **out,mf_error_info *error)
{
    static const char *const top[]={"schema","name","dimensions","entities"};
    static const char *const fields[]={"id","label","unit","kind","indexed","initial",
                                       "expression","origin","destination"};
    static const char *const dimfields[]={"name","labels"};
    const node *dn=FIELD(root,"dimensions"),*en=FIELD(root,"entities");
    if (!keys_allowed(root,top,4) || !STR(root,"name") || !dn || dn->type!='[' ||
        !en || en->type!='[') return MF_ERR_EXPRESSION;
    mf_dimension dims[MF_FAMILY_MAX_RANK];
    const char **owned[MF_FAMILY_MAX_RANK]={0};
    size_t rank=0;
    mf_model *model=NULL;
    mf_status st=MF_ERR_EXPRESSION;
    const char *bad=NULL;
    for (const node *d=dn->child;d;d=d->next) {
        if (rank==MF_FAMILY_MAX_RANK || !keys_allowed(d,dimfields,2) || !STR(d,"name"))
            goto done;
        const node *labels=FIELD(d,"labels");
        if (!labels || labels->type!='[') goto done;
        size_t count=0;
        for (const node *l=labels->child;l;l=l->next) {
            if (!str(l) || ++count>MF_FAMILY_MAX_ELEMENTS) goto done;
        }
        if (!count) goto done;
        owned[rank]=calloc(count,sizeof *owned[rank]);
        if (!owned[rank]) { st=MF_ERR_MEMORY;goto done; }
        size_t i=0;
        for (const node *l=labels->child;l;l=l->next) owned[rank][i++]=str(l);
        dims[rank]=(mf_dimension){STR(d,"name"),owned[rank],count};++rank;
    }
    if (!rank) goto done;
    st=mf_model_create(STR(root,"name"),&model);
    if (st!=MF_OK) goto done;
    for (int phase=0;phase<2;++phase) for (const node *e=en->child;e;e=e->next) {
        bad=STR(e,"id");
        mf_kind k;
        const node *indexed=FIELD(e,"indexed"),*initial=FIELD(e,"initial"),
                   *expression=FIELD(e,"expression");
        double x;
        if (!keys_allowed(e,fields,9) || !bad || !STR(e,"unit") ||
            !kind(STR(e,"kind"),&k) || k==MF_DELAY ||
            !indexed || (indexed->type!='t' && indexed->type!='f') ||
            !string_or_null(expression) || !initial ||
            (!(initial->type=='n' && !initial->value) && !number(initial,&x)) ||
            (FIELD(e,"label") && !string_or_null(FIELD(e,"label"))) ||
            (FIELD(e,"origin") && !string_or_null(FIELD(e,"origin"))) ||
            (FIELD(e,"destination") && !string_or_null(FIELD(e,"destination")))) {
            st=MF_ERR_EXPRESSION;goto done;
        }
        family_context c={model,e,k,phase,bad,dims};
        if (indexed->type=='t')
            st=mf_family_expand(bad,dims,rank,str(expression),family_emit,&c);
        else {
            const char *ex=str(expression);
            if (ex && (strchr(ex,'{') || strchr(ex,'}'))) { st=MF_ERR_EXPRESSION;goto done; }
            st=family_emit(bad,ex,NULL,0,0,&c);
        }
        if (st!=MF_OK) goto done;
    }
    bad=NULL;st=mf_validate(model);
done:
    for (size_t i=0;i<rank;++i) free(owned[i]);
    if (st!=MF_OK) {
        describe(error,st,bad,"family","Familia indexada invalida");
        mf_model_destroy(model);
    } else *out=model;
    return st;
}

static mf_status build(const node *root,mf_model **out,mf_error_info *error)
{
    const char *profile=STR(root,"schema");
    if (profile && !strcmp(profile,"vmar.modelfstc.family/0.1")) return build_family(root,out,error);
    static const char *const top[]={"schema","name","entities","hypotheses","causal_edges"};
    static const char *const fields[]={"id","label","unit","source","kind","expression",
        "initial","origin","destination","signed","origin_factor","destination_factor","stages","tau"};
    static const char *const hyp[]={"source","target","sign","domain","evidence"};
    if (!keys_allowed(root,top,5)) return MF_ERR_EXPRESSION;
    const char *schema=STR(root,"schema"), *name=STR(root,"name");
    const node *entities=FIELD(root,"entities");
    if (!schema || strcmp(schema,"vmar.modelfstc.exchange/0.1") || !name ||
        !entities || entities->type!='[') return MF_ERR_EXPRESSION;
    mf_model *m=NULL;
    const char *error_id=NULL, *error_field=NULL, *reason="Modelo no valido";
    mf_status st=mf_model_create(name,&m);
    if (st!=MF_OK) return st;
    for (const node *e=entities->child;e;e=e->next) {
        error_id=STR(e,"id"); error_field="entity"; reason="Entidad o tipo de campo invalido";
        mf_kind k;
        if (!keys_allowed(e,fields,14) || !kind(STR(e,"kind"),&k) ||
            !string_or_null(FIELD(e,"label")) || !string_or_null(FIELD(e,"source"))) {
            st=MF_ERR_EXPRESSION; goto done;
        }
        mf_entity_spec spec={STR(e,"id"),STR(e,"label"),STR(e,"unit"),STR(e,"source"),k};
        st=mf_add_entity(m,&spec);
        if (st!=MF_OK) goto done;
        const node *initial=FIELD(e,"initial"), *expr=FIELD(e,"expression");
        double x;
        error_field="expression"; reason="Se requiere expression de tipo cadena o null";
        if (!initial || !expr || !string_or_null(expr)) { st=MF_ERR_EXPRESSION; goto done; }
        error_field="initial"; reason="Valor inicial invalido";
        if (!(initial->type=='n' && !initial->value)) {
            if (!number(initial,&x)) { st=MF_ERR_EXPRESSION; goto done; }
            st=mf_set_initial(m,spec.id,x);
        }
        error_field="expression"; reason="Expresion invalida";
        if (st==MF_OK && k!=MF_DELAY && str(expr)) st=mf_set_expression(m,spec.id,str(expr));
        if (st==MF_OK && k==MF_DELAY) {
            double tau, stages;
            if (!number(FIELD(e,"tau"),&tau) || !number(FIELD(e,"stages"),&stages) ||
                stages<1 || stages>MF_DELAY_MAX_STAGES || floor(stages)!=stages ||
                !number(initial,&x) || !str(expr)) { st=MF_ERR_EXPRESSION; goto done; }
            st=mf_configure_delay(m,spec.id,str(expr),tau,(size_t)stages,x);
        }
        if (st!=MF_OK) goto done;
    }
    for (const node *e=entities->child;e;e=e->next) {
        if (strcmp(STR(e,"kind"),"flow")) continue;
        error_id=STR(e,"id"); error_field="flow"; reason="Conexiones o factores de flujo invalidos";
        const node *o=FIELD(e,"origin"), *d=FIELD(e,"destination"), *sg=FIELD(e,"signed");
        double a,b;
        if (!string_or_null(o) || !string_or_null(d) || !sg || (sg->type!='t' && sg->type!='f') ||
            !number(FIELD(e,"origin_factor"),&a) || !number(FIELD(e,"destination_factor"),&b)) {
            st=MF_ERR_EXPRESSION; goto done;
        }
        mf_flow_spec f={STR(e,"id"),str(o),str(d),sg->type=='t'};
        st=mf_bind_flow_scaled(m,&f,a,b);
        if (st!=MF_OK) goto done;
    }
    const node *hs=FIELD(root,"hypotheses");
    const node *edges=FIELD(root,"causal_edges");
    if (!edges || (edges->type!='[' && !(edges->type=='n' && !edges->value))) {
        st=MF_ERR_EXPRESSION; goto done;
    }
    if (hs && hs->type!='[') { st=MF_ERR_EXPRESSION; goto done; }
    if (hs) for (const node *h=hs->child;h;h=h->next) {
        mf_sign sign;
        if (!keys_allowed(h,hyp,5) || !sign_value(STR(h,"sign"),&sign) ||
            !string_or_null(FIELD(h,"domain")) || !string_or_null(FIELD(h,"evidence"))) {
            st=MF_ERR_EXPRESSION; goto done;
        }
        mf_causal_spec link={STR(h,"source"),STR(h,"target"),sign,STR(h,"domain"),STR(h,"evidence")};
        st=mf_add_causal_hypothesis(m,&link);
        if (st!=MF_OK) goto done;
    }
    /* Legacy H08 has no hypotheses array. Recover only explicitly typed hypotheses. */
    if (!hs && edges->type=='[') for (const node *e=edges->child;e;e=e->next) {
        const char *k=STR(e,"kind");
        if (!k) { st=MF_ERR_EXPRESSION; goto done; }
        if (strcmp(k,"hypothesis")) continue;
        mf_sign sign;
        if (!sign_value(STR(e,"sign"),&sign)) { st=MF_ERR_EXPRESSION; goto done; }
        mf_causal_spec link={STR(e,"source"),STR(e,"target"),sign,STR(e,"domain"),STR(e,"evidence")};
        st=mf_add_causal_hypothesis(m,&link);
        if (st!=MF_OK) goto done;
    }
    error_id=NULL; error_field="model"; reason="Modelo no valido";
    st=mf_validate(m);
    if (st!=MF_OK) {
        const mf_diagnostic *d=mf_diagnostic_at(m,0);
        if (d) {
            error_id=d->entity_id; reason=d->message;
            if (error_id) error_field="expression";
        }
    }
done:
    if (st!=MF_OK) describe(error,st,error_id,error_field,reason);
    if (st!=MF_OK) mf_model_destroy(m);
    else *out=m;
    return st;
}
mf_status mf_import_json_ex(FILE *stream,mf_model **out,mf_error_info *error)
{
    if (error) memset(error,0,sizeof(*error));
    if (!out || !stream) {
        if (out) *out=NULL;
        describe(error,MF_ERR_ARGUMENT,NULL,"stream","Argumento invalido");
        return MF_ERR_ARGUMENT;
    }
    *out=NULL;
    unsigned char *buf=malloc(MAX_BYTES+1);
    if (!buf) { describe(error,MF_ERR_MEMORY,NULL,"stream","Memoria insuficiente"); return MF_ERR_MEMORY; }
    size_t n=fread(buf,1,MAX_BYTES+1,stream);
    if (ferror(stream)) { free(buf); describe(error,MF_ERR_IO,NULL,"stream","Error de lectura"); return MF_ERR_IO; }
    if (n>MAX_BYTES) { free(buf); describe(error,MF_ERR_DOMAIN,NULL,"stream","Archivo demasiado grande"); return MF_ERR_DOMAIN; }
    reader r={buf,buf+n,0,MF_ERR_EXPRESSION};
    node *root=parse(&r,0);
    space(&r);
    mf_status st;
    if (root && r.p==r.end) st=build(root,out,error);
    else {
        st=r.error;
        describe(error,st,NULL,"json","Sintaxis JSON invalida");
        if (error) {
            error->offset=(size_t)(r.p-buf); error->line=1; error->column=1;
            for (size_t i=0;i<error->offset;++i) {
                if (buf[i]=='\n') { ++error->line; error->column=1; }
                else ++error->column;
            }
        }
    }
    if (st!=MF_OK && error && error->status==MF_OK)
        describe(error,st,NULL,"model","Esquema o modelo invalido");
    destroy(root); free(buf); return st;
}

mf_status mf_import_json(FILE *stream,mf_model **out)
{ return mf_import_json_ex(stream,out,NULL); }
