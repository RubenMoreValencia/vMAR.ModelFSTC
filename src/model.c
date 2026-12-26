#include "vmar_modelfstc/model.h"
#include "vmar_modelfstc/family.h"
#include "vmar_modelfstc/causal.h"
#include "vmar_modelfstc/delay.h"
#include "vmar_modelfstc/export.h"
#include "vmar_modelfstc/import.h"
#include "vmar_modelfstc/xmile.h"
#include <stdio.h>
#include <locale.h>
#include <math.h>
#include <stdint.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    mf_entity_spec spec;
    char *expression;
    double initial;
    int has_initial;
    char *origin, *destination;
    int bound, signed_flow;
    double origin_factor, destination_factor;
    double delay_tau;
    size_t delay_stages;
    int delay_configured;
    mf_family_member family;
} entity;

struct mf_model {
    char *name;
    entity *items;
    size_t count;
    mf_causal_spec *links;
    size_t link_count;
    mf_diagnostic diagnostic;
    int has_diagnostic;
};
struct mf_compiled { mf_model *model; };

static char *copy_string(const char *s)
{
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}
static int valid_id(const char *s) { return s && *s; }
static mf_status fail(mf_model *m, mf_status status, const char *message)
{
    if (m) {
        m->diagnostic = (mf_diagnostic){status, NULL, message};
        m->has_diagnostic = 1;
    }
    return status;
}
static void clear_diag(mf_model *m) { if (m) m->has_diagnostic = 0; }
static entity *find(const mf_model *m, const char *id)
{
    if (!m || !id) return NULL;
    for (size_t i=0; i<m->count; ++i)
        if (strcmp(m->items[i].spec.id,id)==0) return &m->items[i];
    return NULL;
}
static void free_entity(entity *e)
{
    free((void *)e->spec.id); free((void *)e->spec.label);
    free((void *)e->spec.unit_id); free((void *)e->spec.source);
    free(e->expression); free(e->origin); free(e->destination);
    free((void *)e->family.base);
    for (size_t d=0;d<e->family.rank;++d) {
        free((void *)e->family.dimension[d]); free((void *)e->family.label[d]);
    }
}
static void free_link(mf_causal_spec *l)
{
    free((void *)l->source_id); free((void *)l->target_id);
    free((void *)l->domain); free((void *)l->evidence);
}
mf_status mf_model_create(const char *name, mf_model **out)
{
    if (!out) return MF_ERR_ARGUMENT;
    *out = NULL;
    if (!valid_id(name)) return MF_ERR_ARGUMENT;
    mf_model *m = calloc(1,sizeof(*m));
    if (!m) return MF_ERR_MEMORY;
    m->name = copy_string(name);
    if (!m->name) { free(m); return MF_ERR_MEMORY; }
    *out=m; return MF_OK;
}
void mf_model_destroy(mf_model *m)
{
    if (!m) return;
    for (size_t i=0;i<m->count;++i) free_entity(&m->items[i]);
    for (size_t i=0;i<m->link_count;++i) free_link(&m->links[i]);
    free(m->items); free(m->links); free(m->name); free(m);
}
mf_status mf_add_entity(mf_model *m, const mf_entity_spec *s)
{
    if (!m || !s || !valid_id(s->id) || !valid_id(s->unit_id) ||
        s->kind < MF_STOCK || s->kind > MF_DELAY)
        return fail(m,MF_ERR_ARGUMENT,"Entidad invalida");
    if (find(m,s->id)) return fail(m,MF_ERR_DUPLICATE,"Identificador duplicado");
    entity e = {0};
    e.spec = *s;
    e.spec.id=copy_string(s->id); e.spec.label=copy_string(s->label);
    e.spec.unit_id=copy_string(s->unit_id); e.spec.source=copy_string(s->source);
    if (!e.spec.id || !e.spec.unit_id || (s->label && !e.spec.label) ||
        (s->source && !e.spec.source)) {
        free_entity(&e); return fail(m,MF_ERR_MEMORY,"Memoria insuficiente");
    }
    entity *p = realloc(m->items,(m->count+1)*sizeof(*p));
    if (!p) { free_entity(&e); return fail(m,MF_ERR_MEMORY,"Memoria insuficiente"); }
    m->items=p; m->items[m->count++]=e; clear_diag(m); return MF_OK;
}
mf_status mf_set_family_member(mf_model *m,const char *id,const char *base,
    const mf_dimension *dims,const size_t *indices,size_t rank,size_t ordinal)
{
    entity *e=find(m,id);
    if (!e) return fail(m,MF_ERR_REFERENCE,"Entidad inexistente");
    if (!valid_id(base) || !dims || !indices || !rank || rank>MF_FAMILY_MAX_RANK)
        return fail(m,MF_ERR_ARGUMENT,"Familia invalida");
    if (e->family.rank) return fail(m,MF_ERR_DUPLICATE,"Familia ya asignada");
    mf_family_member f={0};
    f.base=copy_string(base); f.ordinal=ordinal;
    if (!f.base) return fail(m,MF_ERR_MEMORY,"Memoria insuficiente");
    for (size_t d=0;d<rank;++d) {
        if (!valid_id(dims[d].name) || !dims[d].labels ||
            indices[d]>=dims[d].count || !valid_id(dims[d].labels[indices[d]])) {
            free((void *)f.base);
            for (size_t j=0;j<f.rank;++j) {
                free((void *)f.dimension[j]); free((void *)f.label[j]);
            }
            return fail(m,MF_ERR_ARGUMENT,"Indice de familia invalido");
        }
        f.dimension[d]=copy_string(dims[d].name);
        f.label[d]=copy_string(dims[d].labels[indices[d]]);
        f.index[d]=indices[d]; ++f.rank;
        if (!f.dimension[d] || !f.label[d]) {
            free((void *)f.base);
            for (size_t j=0;j<f.rank;++j) {
                free((void *)f.dimension[j]); free((void *)f.label[j]);
            }
            return fail(m,MF_ERR_MEMORY,"Memoria insuficiente");
        }
    }
    e->family=f; clear_diag(m); return MF_OK;
}
mf_status mf_compiled_family_at(const mf_compiled *c,size_t i,mf_family_member *out)
{
    if (!c || !out) return MF_ERR_ARGUMENT;
    if (i>=c->model->count || !c->model->items[i].family.rank) return MF_ERR_REFERENCE;
    *out=c->model->items[i].family; return MF_OK;
}
mf_status mf_set_expression(mf_model *m,const char *id,const char *expression)
{
    if (!m || !valid_id(expression)) return fail(m,MF_ERR_ARGUMENT,"Expresion invalida");
    entity *e=find(m,id);
    if (!e) return fail(m,MF_ERR_REFERENCE,"Entidad inexistente");
    char *p=copy_string(expression);
    if (!p) return fail(m,MF_ERR_MEMORY,"Memoria insuficiente");
    free(e->expression); e->expression=p; clear_diag(m); return MF_OK;
}
mf_status mf_set_initial(mf_model *m,const char *id,double value)
{
    if (!m || !isfinite(value)) return fail(m,MF_ERR_ARGUMENT,"Valor inicial invalido");
    entity *e=find(m,id);
    if (!e) return fail(m,MF_ERR_REFERENCE,"Entidad inexistente");
    e->initial=value; e->has_initial=1; clear_diag(m); return MF_OK;
}
mf_status mf_bind_flow_scaled(mf_model *m,const mf_flow_spec *s,
                              double origin_factor,double destination_factor)
{
    if (!isfinite(origin_factor) || !isfinite(destination_factor) ||
        origin_factor<=0 || destination_factor<=0)
        return fail(m,MF_ERR_ARGUMENT,"Factor de conversion invalido");
    if (!m || !s || (!s->origin_id && !s->destination_id))
        return fail(m,MF_ERR_ARGUMENT,"Extremos invalidos");
    entity *e=find(m,s->flow_id), *o=find(m,s->origin_id), *d=find(m,s->destination_id);
    if (!e || e->spec.kind!=MF_FLOW || (s->origin_id && (!o || o->spec.kind!=MF_STOCK)) ||
        (s->destination_id && (!d || d->spec.kind!=MF_STOCK)) || (o && o==d))
        return fail(m,MF_ERR_REFERENCE,"Extremo o flujo inexistente");
    char *a=copy_string(s->origin_id), *b=copy_string(s->destination_id);
    if ((s->origin_id && !a) || (s->destination_id && !b)) {
        free(a); free(b); return fail(m,MF_ERR_MEMORY,"Memoria insuficiente");
    }
    free(e->origin); free(e->destination);
    e->origin=a; e->destination=b; e->bound=1; e->signed_flow=!!s->signed_flow;
    e->origin_factor=origin_factor; e->destination_factor=destination_factor;
    clear_diag(m); return MF_OK;
}
mf_status mf_bind_flow(mf_model *m,const mf_flow_spec *s)
{
    return mf_bind_flow_scaled(m,s,1.0,1.0);
}
mf_status mf_add_causal_hypothesis(mf_model *m,const mf_causal_spec *s)
{
    if (!m || !s || s->sign < MF_SIGN_UNKNOWN || s->sign > MF_SIGN_ZERO)
        return fail(m,MF_ERR_ARGUMENT,"Hipotesis invalida");
    if (!find(m,s->source_id) || !find(m,s->target_id))
        return fail(m,MF_ERR_REFERENCE,"Referencia causal inexistente");
    mf_causal_spec l={copy_string(s->source_id),copy_string(s->target_id),s->sign,
                      copy_string(s->domain),copy_string(s->evidence)};
    if (!l.source_id || !l.target_id || (s->domain && !l.domain) || (s->evidence && !l.evidence)) {
        free_link(&l); return fail(m,MF_ERR_MEMORY,"Memoria insuficiente");
    }
    mf_causal_spec *p=realloc(m->links,(m->link_count+1)*sizeof(*p));
    if (!p) { free_link(&l); return fail(m,MF_ERR_MEMORY,"Memoria insuficiente"); }
    m->links=p; m->links[m->link_count++]=l; clear_diag(m); return MF_OK;
}
static mf_status validate_expressions(const mf_model *m);
static size_t invalid_expression_owner(const mf_model *m);
static mf_status check(const mf_model *m)
{
    if (!m || !m->count) return MF_ERR_ARGUMENT;
    for (size_t i=0;i<m->count;++i) {
        const entity *e=&m->items[i];
        if ((e->spec.kind==MF_STOCK || e->spec.kind==MF_CONSTANT || e->spec.kind==MF_DELAY)
            && !e->has_initial) return MF_ERR_ARGUMENT;
        if (e->spec.kind==MF_DELAY && !e->delay_configured) return MF_ERR_ARGUMENT;
        if (e->spec.kind==MF_FLOW && !e->bound) return MF_ERR_REFERENCE;
        if ((e->spec.kind==MF_FLOW || e->spec.kind==MF_AUX || e->spec.kind==MF_DELAY)
            && !e->expression) return MF_ERR_EXPRESSION;
    }
    return validate_expressions(m);
}
mf_status mf_validate(mf_model *m)
{
    mf_status s=check(m);
    if (s!=MF_OK) {
        fail(m,s,"Revisar iniciales, referencias, expresiones y ciclos");
        for (size_t i=0;m && i<m->count;++i) {
            const entity *e=&m->items[i];
            if (((e->spec.kind==MF_STOCK || e->spec.kind==MF_CONSTANT || e->spec.kind==MF_DELAY) && !e->has_initial) ||
                (e->spec.kind==MF_DELAY && !e->delay_configured) ||
                (e->spec.kind==MF_FLOW && !e->bound) ||
                ((e->spec.kind==MF_FLOW || e->spec.kind==MF_AUX || e->spec.kind==MF_DELAY) && !e->expression)) {
                m->diagnostic.entity_id=e->spec.id; return s;
            }
        }
        size_t i=invalid_expression_owner(m);
        if (m && i<m->count) {
            m->diagnostic.entity_id=m->items[i].spec.id;
            m->diagnostic.message="Expresion invalida, referencia desconocida o ciclo";
        }
        return s;
    }
    clear_diag(m); return MF_OK;
}
mf_status mf_compile(const mf_model *m,mf_compiled **out)
{
    if (!out) return MF_ERR_ARGUMENT;
    *out=NULL;
    mf_status s=check(m);
    if (s!=MF_OK) return s;
    mf_model *copy=NULL;
    s=mf_model_create(m->name,&copy);
    if (s!=MF_OK) return s;
    for (size_t i=0;i<m->count && s==MF_OK;++i) {
        const entity *e=&m->items[i];
        s=mf_add_entity(copy,&e->spec);
        if (s==MF_OK && e->expression) s=mf_set_expression(copy,e->spec.id,e->expression);
        if (s==MF_OK && e->has_initial) s=mf_set_initial(copy,e->spec.id,e->initial);
        if (s==MF_OK && e->family.rank) {
            const mf_family_member *f=&e->family;
            mf_dimension dims[MF_FAMILY_MAX_RANK];
            const char *labels[MF_FAMILY_MAX_RANK][1];
            size_t indices[MF_FAMILY_MAX_RANK]={0};
            for (size_t d=0;d<f->rank;++d) {
                labels[d][0]=f->label[d];
                dims[d]=(mf_dimension){f->dimension[d],labels[d],1};
            }
            s=mf_set_family_member(copy,e->spec.id,f->base,dims,indices,f->rank,f->ordinal);
            if (s==MF_OK) {
                entity *dest=find(copy,e->spec.id);
                for (size_t d=0;d<f->rank;++d) dest->family.index[d]=f->index[d];
            }
        }
        if (s==MF_OK && e->delay_configured) {
            entity *d=find(copy,e->spec.id);
            d->delay_tau=e->delay_tau; d->delay_stages=e->delay_stages;
            d->delay_configured=1;
        }
    }
    for (size_t i=0;i<m->count && s==MF_OK;++i) {
        const entity *e=&m->items[i];
        if (e->bound) {
            mf_flow_spec f={e->spec.id,e->origin,e->destination,e->signed_flow};
            s=mf_bind_flow_scaled(copy,&f,e->origin_factor,e->destination_factor);
        }
    }
    for (size_t i=0;i<m->link_count && s==MF_OK;++i) s=mf_add_causal_hypothesis(copy,&m->links[i]);
    if (s!=MF_OK) { mf_model_destroy(copy); return s; }
    mf_compiled *c=malloc(sizeof(*c));
    if (!c) { mf_model_destroy(copy); return MF_ERR_MEMORY; }
    c->model=copy; *out=c; return MF_OK;
}
void mf_compiled_destroy(mf_compiled *c)
{
    if (c) { mf_model_destroy(c->model); free(c); }
}
size_t mf_diagnostic_count(const mf_model *m) { return m && m->has_diagnostic ? 1u : 0u; }
const mf_diagnostic *mf_diagnostic_at(const mf_model *m,size_t index)
{
    return m && m->has_diagnostic && index==0 ? &m->diagnostic : NULL;
}

size_t mf_compiled_entity_count(const mf_compiled *c)
{
    return c && c->model ? c->model->count : 0;
}
const mf_entity_spec *mf_compiled_entity_at(const mf_compiled *c,size_t index)
{
    return c && c->model && index<c->model->count ? &c->model->items[index].spec : NULL;
}

static const entity *nth_kind(const mf_compiled *c, mf_kind kind, size_t n)
{
    if (!c || !c->model) return NULL;
    for (size_t i=0;i<c->model->count;++i) {
        const entity *e=&c->model->items[i];
        if (e->spec.kind==kind && n--==0) return e;
    }
    return NULL;
}

mf_status mf_balance_shape(const mf_compiled *c,size_t *stocks,size_t *flows)
{
    if (!c || !c->model || !stocks || !flows || stocks==flows) return MF_ERR_ARGUMENT;
    size_t ns=0,nf=0;
    for (size_t i=0;i<c->model->count;++i) {
        ns+=(c->model->items[i].spec.kind==MF_STOCK);
        nf+=(c->model->items[i].spec.kind==MF_FLOW);
    }
    *stocks=ns; *flows=nf; return MF_OK;
}
const char *mf_balance_stock_id(const mf_compiled *c,size_t n)
{
    const entity *e=nth_kind(c,MF_STOCK,n);
    return e ? e->spec.id : NULL;
}
const char *mf_balance_flow_id(const mf_compiled *c,size_t n)
{
    const entity *e=nth_kind(c,MF_FLOW,n);
    return e ? e->spec.id : NULL;
}
mf_status mf_compiled_flow_ends(const mf_compiled *c,const char *id,
    const char **origin,const char **destination)
{
    if (!c || !c->model || !id || !origin || !destination || origin==destination) return MF_ERR_ARGUMENT;
    const entity *e=find(c->model,id);
    if (!e || e->spec.kind!=MF_FLOW || !e->bound) return MF_ERR_REFERENCE;
    *origin=e->origin; *destination=e->destination; return MF_OK;
}
static double coefficient(const entity *flow,const char *stock)
{
    double value=0;
    if (flow->origin && strcmp(flow->origin,stock)==0) value-=flow->origin_factor;
    if (flow->destination && strcmp(flow->destination,stock)==0) value+=flow->destination_factor;
    return value;
}
mf_status mf_balance_incidence(const mf_compiled *c,double *matrix,size_t capacity)
{
    size_t ns=0,nf=0;
    if (mf_balance_shape(c,&ns,&nf)!=MF_OK || (nf && ns>SIZE_MAX/nf)) return MF_ERR_ARGUMENT;
    size_t needed=ns*nf;
    if (capacity<needed || (needed && !matrix)) return MF_ERR_ARGUMENT;
    for (size_t i=0;i<ns;++i)
        for (size_t j=0;j<nf;++j)
            matrix[i*nf+j]=coefficient(nth_kind(c,MF_FLOW,j),nth_kind(c,MF_STOCK,i)->spec.id);
    return MF_OK;
}
mf_status mf_balance_evaluate(const mf_compiled *c,const double *rates,
                              size_t rate_count,double *derivative,size_t capacity)
{
    size_t ns=0,nf=0;
    if (mf_balance_shape(c,&ns,&nf)!=MF_OK || rate_count!=nf || capacity<ns ||
        (nf && !rates) || (ns && !derivative) || ns>SIZE_MAX/sizeof(double))
        return MF_ERR_ARGUMENT;
    for (size_t j=0;j<nf;++j) {
        const entity *flow=nth_kind(c,MF_FLOW,j);
        if (!isfinite(rates[j]) || (!flow->signed_flow && rates[j]<0)) return MF_ERR_DOMAIN;
    }
    double *tmp=ns ? calloc(ns,sizeof(*tmp)) : NULL;
    if (ns && !tmp) return MF_ERR_MEMORY;
    for (size_t i=0;i<ns;++i) {
        const char *id=nth_kind(c,MF_STOCK,i)->spec.id;
        for (size_t j=0;j<nf;++j) {
            tmp[i]+=coefficient(nth_kind(c,MF_FLOW,j),id)*rates[j];
            if (!isfinite(tmp[i])) { free(tmp); return MF_ERR_DOMAIN; }
        }
    }
    if (ns) memcpy(derivative,tmp,ns*sizeof(*tmp));
    free(tmp); return MF_OK;
}

/* Gramática: aritmética y funciones matemáticas de aridad fija. */
typedef struct {
    const mf_model *model;
    const double *input;
    double *result;
    unsigned char *state;
    mf_status status;
    int validate;
    size_t query_owner;
    unsigned char *direct;
    int local;
} eval_context;

typedef struct { const char *pos; eval_context *ctx; size_t owner; } parser;

static void skip_space(parser *p)
{
    while (isspace((unsigned char)*p->pos)) ++p->pos;
}
static void set_error(eval_context *c,mf_status status)
{
    if (c->status==MF_OK) c->status=status;
}
static double expression(parser *p,unsigned depth);
static double evaluate_entity(eval_context *c,size_t index,unsigned depth);

static double factor(parser *p,unsigned depth)
{
    eval_context *c=p->ctx;
    if (depth>128) { set_error(c,MF_ERR_EXPRESSION); return 0; }
    skip_space(p);
    char ch=*p->pos;
    if (ch=='+' || ch=='-') {
        ++p->pos;
        double v=factor(p,depth+1);
        return ch=='-' ? -v : v;
    }
    if (ch=='(') {
        ++p->pos;
        double v=expression(p,depth+1);
        skip_space(p);
        if (*p->pos!=')') set_error(c,MF_ERR_EXPRESSION);
        else ++p->pos;
        return v;
    }
    if (isdigit((unsigned char)ch) || ch=='.') {
        const char *start=p->pos;
        while (isdigit((unsigned char)*p->pos)) ++p->pos;
        if (*p->pos=='.') {
            ++p->pos;
            while (isdigit((unsigned char)*p->pos)) ++p->pos;
        }
        if (*p->pos=='e' || *p->pos=='E') {
            ++p->pos;
            if (*p->pos=='+' || *p->pos=='-') ++p->pos;
            if (!isdigit((unsigned char)*p->pos)) {
                set_error(c,MF_ERR_EXPRESSION); return 0;
            }
            while (isdigit((unsigned char)*p->pos)) ++p->pos;
        }
        size_t n=(size_t)(p->pos-start);
        char token[128];
        if (!n || n>=sizeof(token) || (n==1 && *start=='.')) {
            set_error(c,MF_ERR_EXPRESSION); return 0;
        }
        memcpy(token,start,n); token[n]='\0';
        char *end=NULL;
        double v=strtod(token,&end);
        if (*end || !isfinite(v)) { set_error(c,MF_ERR_EXPRESSION); return 0; }
        return v;
    }
    if (isalpha((unsigned char)ch) || ch=='_') {
        const char *start=p->pos++;
        while (isalnum((unsigned char)*p->pos) || *p->pos=='_') ++p->pos;
        size_t len=(size_t)(p->pos-start);
        skip_space(p);
        if (*p->pos=='(') {
            int is_min=len==3 && strncmp(start,"min",3)==0;
            int is_max=len==3 && strncmp(start,"max",3)==0;
            int is_pow=len==3 && strncmp(start,"pow",3)==0;
            int is_exp=len==3 && strncmp(start,"exp",3)==0;
            int is_log=len==3 && strncmp(start,"log",3)==0;
            int is_sqrt=len==4 && strncmp(start,"sqrt",4)==0;
            int binary=is_min || is_max || is_pow;
            if (!binary && !is_exp && !is_log && !is_sqrt) {
                set_error(c,MF_ERR_EXPRESSION); return 0;
            }
            ++p->pos;
            double a=expression(p,depth+1), b=0;
            skip_space(p);
            if (binary) {
                if (*p->pos!=',') { set_error(c,MF_ERR_EXPRESSION); return 0; }
                ++p->pos; b=expression(p,depth+1); skip_space(p);
            }
            if (*p->pos!=')') { set_error(c,MF_ERR_EXPRESSION); return 0; }
            ++p->pos;
            if (c->validate || c->status!=MF_OK) return 0;
            double v=0;
            if (is_min) v=a<b?a:b;
            else if (is_max) v=a>b?a:b;
            else if (is_pow) {
                /* Potencia real. Se rechaza 0^0 y bases negativas con exponente no entero. */
                if ((a==0 && b<=0) || (a<0 && trunc(b)!=b)) {
                    set_error(c,MF_ERR_DOMAIN); return 0;
                }
                v=pow(a,b);
            } else if (is_exp) v=exp(a);
            else if (is_log) {
                if (a<=0) { set_error(c,MF_ERR_DOMAIN); return 0; }
                v=log(a);
            } else {
                if (a<0) { set_error(c,MF_ERR_DOMAIN); return 0; }
                v=sqrt(a);
            }
            if (!isfinite(v)) set_error(c,MF_ERR_DOMAIN);
            return v;
        }
        for (size_t i=0;i<c->model->count;++i) {
            const char *id=c->model->items[i].spec.id;
            if (strlen(id)==len && strncmp(id,start,len)==0) {
                if (c->direct && p->owner==c->query_owner) c->direct[i]=1;
                if (c->local) {
                    if (!isfinite(c->input[i])) set_error(c,MF_ERR_DOMAIN);
                    return c->input[i];
                }
                return evaluate_entity(c,i,depth+1);
            }
        }
        set_error(c,MF_ERR_REFERENCE); return 0;
    }
    set_error(c,MF_ERR_EXPRESSION); return 0;
}
static double term(parser *p,unsigned depth)
{
    double v=factor(p,depth);
    while (p->ctx->status==MF_OK) {
        skip_space(p);
        char op=*p->pos;
        if (op!='*' && op!='/') break;
        ++p->pos;
        double b=factor(p,depth);
        if (!p->ctx->validate) {
            if (op=='/' && b==0) { set_error(p->ctx,MF_ERR_DOMAIN); break; }
            v=op=='*' ? v*b : v/b;
            if (!isfinite(v)) set_error(p->ctx,MF_ERR_DOMAIN);
        }
    }
    return v;
}
static double expression(parser *p,unsigned depth)
{
    double v=term(p,depth);
    while (p->ctx->status==MF_OK) {
        skip_space(p);
        char op=*p->pos;
        if (op!='+' && op!='-') break;
        ++p->pos;
        double b=term(p,depth);
        if (!p->ctx->validate) {
            v=op=='+' ? v+b : v-b;
            if (!isfinite(v)) set_error(p->ctx,MF_ERR_DOMAIN);
        }
    }
    return v;
}
static double evaluate_entity(eval_context *c,size_t index,unsigned depth)
{
    if (c->status!=MF_OK) return 0;
    if (depth>128) { set_error(c,MF_ERR_EXPRESSION); return 0; }
    if (c->state[index]==2) return c->result[index];
    if (c->state[index]==1) { set_error(c,MF_ERR_CYCLE); return 0; }
    const entity *e=&c->model->items[index];
    c->state[index]=1;
    double v=0;
    if (e->spec.kind==MF_AUX || e->spec.kind==MF_FLOW) {
        if (!e->expression) { set_error(c,MF_ERR_EXPRESSION); return 0; }
        parser p={e->expression,c,index};
        v=expression(&p,depth+1);
        skip_space(&p);
        if (*p.pos) set_error(c,MF_ERR_EXPRESSION);
    } else if (!c->validate) {
        v=e->spec.kind==MF_CONSTANT ? e->initial : c->input[index];
        if (!isfinite(v)) set_error(c,MF_ERR_DOMAIN);
    }
    c->result[index]=v;
    c->state[index]=2;
    return v;
}
static mf_status evaluate_all(const mf_model *m,const double *input,double *result,int validate)
{
    if (!m || !m->count || m->count>SIZE_MAX/sizeof(double)) return MF_ERR_ARGUMENT;
    unsigned char *state=calloc(m->count,sizeof(*state));
    if (!state) return MF_ERR_MEMORY;
    eval_context c={m,input,result,state,MF_OK,validate,0,NULL,0};
    for (size_t i=0;i<m->count && c.status==MF_OK;++i) evaluate_entity(&c,i,0);
    free(state);
    return c.status;
}
static mf_status validate_expressions(const mf_model *m)
{
    if (!m || !m->count || m->count>SIZE_MAX/sizeof(double)) return MF_ERR_ARGUMENT;
    double *result=calloc(m->count,sizeof(*result));
    if (!result) return MF_ERR_MEMORY;
    mf_status status=evaluate_all(m,NULL,result,1);
    unsigned char *state=calloc(m->count,1);
    if (!state) { free(result); return MF_ERR_MEMORY; }
    eval_context ctx={m,NULL,result,state,status,1,0,NULL,0};
    for (size_t i=0;i<m->count && ctx.status==MF_OK;++i) {
        if (m->items[i].spec.kind!=MF_DELAY) continue;
        parser p={m->items[i].expression,&ctx,i};
        (void)expression(&p,0); skip_space(&p);
        if (*p.pos) set_error(&ctx,MF_ERR_EXPRESSION);
    }
    status=ctx.status;
    free(state); free(result); return status;
}
static size_t invalid_expression_owner(const mf_model *m)
{
    if (!m || !m->count) return SIZE_MAX;
    double *values=calloc(m->count,sizeof(*values));
    unsigned char *state=calloc(m->count,1);
    if (!values || !state) { free(values); free(state); return SIZE_MAX; }
    eval_context ctx={m,NULL,values,state,MF_OK,1,0,NULL,0};
    size_t i=0;
    for (;i<m->count;++i) {
        if (m->items[i].spec.kind==MF_DELAY && m->items[i].expression) {
            parser p={m->items[i].expression,&ctx,i};
            (void)expression(&p,0); skip_space(&p);
            if (*p.pos) set_error(&ctx,MF_ERR_EXPRESSION);
        } else (void)evaluate_entity(&ctx,i,0);
        if (ctx.status!=MF_OK) break;
    }
    free(values); free(state); return i;
}
mf_status mf_evaluate(const mf_compiled *c,const double *values,size_t count,
                      double *output,size_t capacity)
{
    if (!c || !c->model || !values || !output || count!=c->model->count ||
        capacity<c->model->count || count>SIZE_MAX/sizeof(double)) return MF_ERR_ARGUMENT;
    double *result=calloc(count,sizeof(*result));
    if (!result) return MF_ERR_MEMORY;
    mf_status status=evaluate_all(c->model,values,result,0);
    if (status==MF_OK) memcpy(output,result,count*sizeof(*result));
    free(result); return status;
}
mf_status mf_dependencies(const mf_compiled *c,const char *id,size_t *indices,
                          size_t capacity,size_t *count)
{
    if (!c || !c->model || !id || !count || (!indices && capacity)) return MF_ERR_ARGUMENT;
    const mf_model *m=c->model;
    const entity *e=find(m,id);
    if (!e) return MF_ERR_REFERENCE;
    if (m->count>SIZE_MAX/sizeof(double)) return MF_ERR_ARGUMENT;
    unsigned char *state=calloc(m->count,1), *direct=calloc(m->count,1);
    double *result=calloc(m->count,sizeof(*result));
    if (!state || !direct || !result) {
        free(state); free(direct); free(result); return MF_ERR_MEMORY;
    }
    eval_context ctx={m,NULL,result,state,MF_OK,1,(size_t)(e-m->items),direct,0};
    if (e->spec.kind==MF_DELAY) {
        parser p={e->expression,&ctx,ctx.query_owner};
        (void)expression(&p,0); skip_space(&p);
        if (*p.pos) set_error(&ctx,MF_ERR_EXPRESSION);
    } else {
        evaluate_entity(&ctx,ctx.query_owner,0);
    }
    size_t n=0;
    for (size_t i=0;i<m->count;++i) n+=direct[i]!=0;
    if (ctx.status==MF_OK && indices && capacity<n) ctx.status=MF_ERR_ARGUMENT;
    if (ctx.status==MF_OK) {
        *count=n;
        if (indices) {
            size_t j=0;
            for (size_t i=0;i<m->count;++i) if (direct[i]) indices[j++]=i;
        }
    }
    free(state); free(direct); free(result);
    return ctx.status;
}

struct mf_causal_graph {
    char **ids;
    size_t nodes;
    mf_edge *edges;
    size_t count;
};
static double magnitude(double x) { return x<0 ? -x : x; }
static mf_status graph_edge(mf_causal_graph *g,mf_edge edge,const char *domain,const char *evidence)
{
    if (g->count>=SIZE_MAX/sizeof(*g->edges)-1) return MF_ERR_MEMORY;
    char *d=copy_string(domain), *e=copy_string(evidence);
    if ((domain && !d) || (evidence && !e)) { free(d); free(e); return MF_ERR_MEMORY; }
    mf_edge *p=realloc(g->edges,(g->count+1)*sizeof(*p));
    if (!p) { free(d); free(e); return MF_ERR_MEMORY; }
    edge.domain=d; edge.evidence=e;
    g->edges=p; g->edges[g->count++]=edge; return MF_OK;
}
void mf_causal_graph_destroy(mf_causal_graph *g)
{
    if (!g) return;
    for (size_t i=0;i<g->nodes;++i) free(g->ids[i]);
    for (size_t i=0;i<g->count;++i) {
        free((void *)g->edges[i].domain); free((void *)g->edges[i].evidence);
    }
    free(g->ids); free(g->edges); free(g);
}
size_t mf_causal_node_count(const mf_causal_graph *g) { return g ? g->nodes : 0; }
const char *mf_causal_node_id(const mf_causal_graph *g,size_t i)
{ return g && i<g->nodes ? g->ids[i] : NULL; }
size_t mf_causal_edge_count(const mf_causal_graph *g) { return g ? g->count : 0; }
const mf_edge *mf_causal_edge_at(const mf_causal_graph *g,size_t i)
{ return g && i<g->count ? &g->edges[i] : NULL; }

static mf_status local_expression(const mf_model *m,size_t target,const double *values,double *out)
{
    eval_context ctx={m,values,NULL,NULL,MF_OK,0,0,NULL,1};
    parser p={m->items[target].expression,&ctx,target};
    double v=expression(&p,0);
    skip_space(&p);
    if (*p.pos) set_error(&ctx,MF_ERR_EXPRESSION);
    if (!isfinite(v)) set_error(&ctx,MF_ERR_DOMAIN);
    if (ctx.status==MF_OK) *out=v;
    return ctx.status;
}
static mf_sign local_sign(double left,double right,double tolerance)
{
    if (magnitude(left)<=tolerance && magnitude(right)<=tolerance) return MF_SIGN_ZERO;
    double scale=magnitude(left)>magnitude(right) ? magnitude(left) : magnitude(right);
    double discrepancy=magnitude(left-right);
    if (!isfinite(discrepancy) || discrepancy>tolerance+0.05*scale) return MF_SIGN_CONDITIONAL;
    if (left>tolerance && right>tolerance) return MF_SIGN_POSITIVE;
    if (left< -tolerance && right< -tolerance) return MF_SIGN_NEGATIVE;
    return MF_SIGN_CONDITIONAL;
}
mf_status mf_causal_graph_create(const mf_compiled *c,const double *values,size_t count,
    double relative_step,double tolerance,mf_causal_graph **out)
{
    if (!out) return MF_ERR_ARGUMENT;
    *out=NULL;
    if (!c || !c->model || !values || count!=c->model->count ||
        !isfinite(relative_step) || relative_step<=0 || !isfinite(tolerance) || tolerance<0 ||
        count>SIZE_MAX/sizeof(double) || count>SIZE_MAX/sizeof(char *) ||
        count>SIZE_MAX/sizeof(size_t)) return MF_ERR_ARGUMENT;
    const mf_model *m=c->model;
    double *base=calloc(count,sizeof(*base)), *work=calloc(count,sizeof(*work));
    size_t *deps=calloc(count,sizeof(*deps));
    mf_causal_graph *g=calloc(1,sizeof(*g));
    if (!base || !work || !deps || !g) {
        free(base); free(work); free(deps); free(g); return MF_ERR_MEMORY;
    }
    mf_status status=mf_evaluate(c,values,count,base,count);
    if (status!=MF_OK) goto done;
    memcpy(work,base,count*sizeof(*work));
    g->ids=calloc(count,sizeof(*g->ids));
    if (!g->ids) { status=MF_ERR_MEMORY; goto done; }
    g->nodes=count;
    for (size_t i=0;i<count;++i) {
        g->ids[i]=copy_string(m->items[i].spec.id);
        if (!g->ids[i]) { status=MF_ERR_MEMORY; goto done; }
    }
    for (size_t target=0;target<count && status==MF_OK;++target) {
        const entity *e=&m->items[target];
        if (e->spec.kind!=MF_AUX && e->spec.kind!=MF_FLOW && e->spec.kind!=MF_DELAY) continue;
        size_t n=0;
        status=mf_dependencies(c,e->spec.id,deps,count,&n);
        for (size_t j=0;j<n && status==MF_OK;++j) {
            size_t source=deps[j];
            mf_edge edge={source,target,e->spec.kind==MF_DELAY ? MF_EDGE_DELAY : MF_EDGE_EXPRESSION,
                          MF_SIGN_UNKNOWN,0,0,0,NULL,NULL};
            double x=base[source], scale=magnitude(x)>1 ? magnitude(x) : 1;
            double h=relative_step*scale, plus=0,minus=0,center=0;
            double xp=x+h, xm=x-h;
            if (isfinite(h) && isfinite(xp) && isfinite(xm) && xp>x && xm<x &&
                local_expression(m,target,base,&center)==MF_OK) {
                work[source]=xp;
                mf_status sp=local_expression(m,target,work,&plus);
                work[source]=xm;
                mf_status sm=local_expression(m,target,work,&minus);
                work[source]=x;
                if (sp==MF_OK && sm==MF_OK) {
                    double left=(center-minus)/(x-xm), right=(plus-center)/(xp-x);
                    if (isfinite(left) && isfinite(right)) {
                        edge.has_slopes=1; edge.slope_left=left; edge.slope_right=right;
                        edge.sign=local_sign(left,right,tolerance);
                    }
                }
            }
            status=graph_edge(g,edge,"punto de evaluacion",
                e->spec.kind==MF_DELAY ? "objetivo de retardo; influencia diferida" : "diferencias finitas locales");
        }
    }
    for (size_t i=0;i<count && status==MF_OK;++i) {
        const entity *e=&m->items[i];
        if (e->spec.kind!=MF_FLOW) continue;
        const char *ends[2]={e->origin,e->destination};
        for (size_t k=0;k<2 && status==MF_OK;++k) {
            if (!ends[k]) continue;
            const entity *stock=find(m,ends[k]);
            if (!stock) { status=MF_ERR_REFERENCE; break; }
            mf_edge edge={i,(size_t)(stock-m->items),MF_EDGE_BALANCE,
                k==0 ? MF_SIGN_NEGATIVE : MF_SIGN_POSITIVE,0,0,0,NULL,NULL};
            status=graph_edge(g,edge,"balance declarado","incidencia del flujo");
        }
    }
    for (size_t i=0;i<m->link_count && status==MF_OK;++i) {
        const mf_causal_spec *l=&m->links[i];
        const entity *a=find(m,l->source_id), *b=find(m,l->target_id);
        if (!a || !b) { status=MF_ERR_REFERENCE; break; }
        mf_edge edge={(size_t)(a-m->items),(size_t)(b-m->items),MF_EDGE_HYPOTHESIS,
                      l->sign,0,0,0,NULL,NULL};
        status=graph_edge(g,edge,l->domain,l->evidence);
    }
done:
    free(base); free(work); free(deps);
    if (status!=MF_OK) { mf_causal_graph_destroy(g); return status; }
    *out=g; return MF_OK;
}

typedef struct {
    const mf_causal_graph *g;
    size_t max_length,max_cycles,max_visits,visits,found;
    size_t *path;
    unsigned char *seen;
    int truncated;
    mf_cycle_visitor visitor;
    void *context;
} cycle_search;
static mf_sign multiply_sign(mf_sign a,mf_sign b)
{
    if (a==MF_SIGN_UNKNOWN || b==MF_SIGN_UNKNOWN) return MF_SIGN_UNKNOWN;
    if (a==MF_SIGN_CONDITIONAL || b==MF_SIGN_CONDITIONAL) return MF_SIGN_CONDITIONAL;
    return a==b ? MF_SIGN_POSITIVE : MF_SIGN_NEGATIVE;
}
static void visit_cycles(cycle_search *s,size_t start,size_t current,size_t length,mf_sign sign)
{
    if (s->truncated) return;
    for (size_t i=0;i<s->g->count;++i) {
        const mf_edge *e=&s->g->edges[i];
        if (e->source!=current || e->kind==MF_EDGE_HYPOTHESIS ||
            e->sign==MF_SIGN_ZERO || e->target<start) continue;
        if (s->visits>=s->max_visits) { s->truncated=1; return; }
        ++s->visits;
        mf_sign next=multiply_sign(sign,e->sign);
        if (e->target==start) {
            if (s->found>=s->max_cycles) { s->truncated=1; return; }
            ++s->found;
            if (s->visitor && s->visitor(s->path,length,next,s->context)) {
                s->truncated=1; return;
            }
        } else if (!s->seen[e->target]) {
            if (length>=s->max_length) { s->truncated=1; return; }
            s->seen[e->target]=1; s->path[length]=e->target;
            visit_cycles(s,start,e->target,length+1,next);
            s->seen[e->target]=0;
            if (s->truncated) return;
        }
    }
}
mf_status mf_causal_cycles(const mf_causal_graph *g,size_t max_length,size_t max_cycles,
    size_t max_visits,mf_cycle_visitor visitor,void *context,size_t *found,int *truncated)
{
    if (!g || !found || !truncated || !max_length || max_length>256 ||
        !max_cycles || !max_visits) return MF_ERR_ARGUMENT;
    size_t length=max_length<g->nodes ? max_length : g->nodes;
    size_t *path=calloc(length ? length : 1,sizeof(*path));
    unsigned char *seen=calloc(g->nodes ? g->nodes : 1,1);
    if (!path || !seen) { free(path); free(seen); return MF_ERR_MEMORY; }
    cycle_search s={g,length,max_cycles,max_visits,0,0,path,seen,0,visitor,context};
    for (size_t i=0;i<g->nodes && !s.truncated;++i) {
        path[0]=i; seen[i]=1;
        visit_cycles(&s,i,i,1,MF_SIGN_POSITIVE);
        seen[i]=0;
    }
    *found=s.found; *truncated=s.truncated;
    free(path); free(seen); return MF_OK;
}

mf_status mf_configure_delay(mf_model *m,const char *id,const char *target,
                             double tau,size_t stages,double initial)
{
    if (!m || !valid_id(target) || !isfinite(tau) || tau<=0 ||
        !stages || stages>MF_DELAY_MAX_STAGES || !isfinite(initial))
        return fail(m,MF_ERR_ARGUMENT,"Retardo invalido");
    entity *e=find(m,id);
    if (!e || e->spec.kind!=MF_DELAY) return fail(m,MF_ERR_REFERENCE,"Retardo inexistente");
    double rate=(double)stages/tau;
    if (!isfinite(rate)) return fail(m,MF_ERR_DOMAIN,"Tasa de retardo no finita");
    mf_status s=mf_set_expression(m,id,target);
    if (s!=MF_OK) return s;
    e->initial=initial; e->has_initial=1; e->delay_tau=tau;
    e->delay_stages=stages; e->delay_configured=1;
    clear_diag(m); return MF_OK;
}
mf_status mf_dynamic_shape(const mf_compiled *c,size_t *states,size_t *entities)
{
    if (!c || !c->model || !states || !entities || states==entities) return MF_ERR_ARGUMENT;
    size_t n=0;
    for (size_t i=0;i<c->model->count;++i) {
        const entity *e=&c->model->items[i];
        size_t add=e->spec.kind==MF_STOCK ? 1 : e->spec.kind==MF_DELAY ? e->delay_stages : 0;
        if (n>SIZE_MAX-add) return MF_ERR_ARGUMENT;
        n+=add;
    }
    *states=n; *entities=c->model->count; return MF_OK;
}
mf_status mf_dynamic_initial(const mf_compiled *c,double *state,size_t capacity)
{
    size_t ns=0,ne=0;
    if (mf_dynamic_shape(c,&ns,&ne)!=MF_OK || capacity<ns || (ns && !state))
        return MF_ERR_ARGUMENT;
    size_t k=0;
    for (size_t i=0;i<ne;++i) {
        const entity *e=&c->model->items[i];
        if (e->spec.kind==MF_STOCK) state[k++]=e->initial;
    }
    for (size_t i=0;i<ne;++i) {
        const entity *e=&c->model->items[i];
        if (e->spec.kind==MF_DELAY)
            for (size_t j=0;j<e->delay_stages;++j) state[k++]=e->initial;
    }
    return MF_OK;
}
mf_status mf_dynamic_values(const mf_compiled *c,const double *state,size_t ns,
    const double *external,size_t ne,double *output,size_t capacity)
{
    size_t n=0,e=0,stocks=0,flows=0;
    if (mf_dynamic_shape(c,&n,&e)!=MF_OK || n!=ns || e!=ne || capacity<ne ||
        (ns && !state) || !external || !output || ne>SIZE_MAX/sizeof(double))
        return MF_ERR_ARGUMENT;
    if (mf_balance_shape(c,&stocks,&flows)!=MF_OK) return MF_ERR_ARGUMENT;
    double *v=calloc(ne,sizeof(*v));
    if (!v) return MF_ERR_MEMORY;
    size_t stock=0,stage=stocks;
    for (size_t i=0;i<ne;++i) {
        const entity *item=&c->model->items[i];
        if (item->spec.kind==MF_STOCK) v[i]=state[stock++];
        else if (item->spec.kind==MF_INPUT) v[i]=external[i];
        else if (item->spec.kind==MF_DELAY) {
            v[i]=state[stage+item->delay_stages-1]; stage+=item->delay_stages;
        }
    }
    mf_status status=mf_evaluate(c,v,ne,output,capacity);
    free(v); return status;
}
mf_status mf_dynamic_field(const mf_compiled *c,const double *state,size_t state_count,
    const double *external,size_t entity_count,double *derivative,size_t capacity)
{
    size_t ns=0,ne=0,nstocks=0,nflows=0;
    if (mf_dynamic_shape(c,&ns,&ne)!=MF_OK || state_count!=ns || entity_count!=ne ||
        capacity<ns || (ns && (!state || !derivative)) || !external ||
        ns>SIZE_MAX/sizeof(double) || ne>SIZE_MAX/sizeof(double))
        return MF_ERR_ARGUMENT;
    if (mf_balance_shape(c,&nstocks,&nflows)!=MF_OK) return MF_ERR_ARGUMENT;
    double *values=calloc(ne,sizeof(*values)), *evaluated=calloc(ne,sizeof(*evaluated));
    double *rates=nflows ? calloc(nflows,sizeof(*rates)) : NULL;
    double *result=ns ? calloc(ns,sizeof(*result)) : NULL;
    if (!values || !evaluated || (nflows && !rates) || (ns && !result)) {
        free(values); free(evaluated); free(rates); free(result); return MF_ERR_MEMORY;
    }
    mf_status status=MF_OK;
    size_t stock=0,stage=nstocks;
    for (size_t i=0;i<ne;++i) {
        const entity *e=&c->model->items[i];
        if (e->spec.kind==MF_STOCK) values[i]=state[stock++];
        if (e->spec.kind==MF_INPUT) values[i]=external[i];
        if (e->spec.kind==MF_DELAY) {
            values[i]=state[stage+e->delay_stages-1];
            stage+=e->delay_stages;
        }
    }
    for (size_t i=0;i<ns;++i) if (!isfinite(state[i])) status=MF_ERR_DOMAIN;
    if (status==MF_OK) status=mf_evaluate(c,values,ne,evaluated,ne);
    size_t flow=0;
    for (size_t i=0;i<ne && status==MF_OK;++i)
        if (c->model->items[i].spec.kind==MF_FLOW) rates[flow++]=evaluated[i];
    if (status==MF_OK) status=mf_balance_evaluate(c,rates,nflows,result,nstocks);
    stage=nstocks;
    for (size_t i=0;i<ne && status==MF_OK;++i) {
        const entity *e=&c->model->items[i];
        if (e->spec.kind!=MF_DELAY) continue;
        double target=0;
        status=local_expression(c->model,i,evaluated,&target);
        if (status!=MF_OK) break;
        double rate=(double)e->delay_stages/e->delay_tau;
        for (size_t j=0;j<e->delay_stages;++j) {
            double previous=j==0 ? target : state[stage+j-1];
            result[stage+j]=rate*(previous-state[stage+j]);
            if (!isfinite(result[stage+j])) { status=MF_ERR_DOMAIN; break; }
        }
        stage+=e->delay_stages;
    }
    if (status==MF_OK && ns) memcpy(derivative,result,ns*sizeof(*result));
    free(values); free(evaluated); free(rates); free(result);
    return status;
}

static mf_status finish_export(FILE *f)
{
    return fflush(f)==0 && !ferror(f) ? MF_OK : MF_ERR_IO;
}
static void json_string(FILE *f,const char *s)
{
    if (!s) { fputs("null",f); return; }
    fputc('"',f);
    for (const unsigned char *p=(const unsigned char *)s;*p;++p) {
        if (*p=='"' || *p=='\\') { fputc('\\',f); fputc(*p,f); }
        else if (*p<32) fprintf(f,"\\u%04x",(unsigned)*p);
        else fputc(*p,f);
    }
    fputc('"',f);
}
static void json_number(FILE *f,double x)
{
    if (!isfinite(x)) { fputs("null",f); return; }
    char buf[64];
    int n=snprintf(buf,sizeof(buf),"%.17g",x);
    if (n<0 || (size_t)n>=sizeof(buf)) { fputs("null",f); return; }
    const char *decimal=localeconv()->decimal_point;
    char *at=decimal && *decimal ? strstr(buf,decimal) : NULL;
    if (at && strcmp(decimal,".")!=0) {
        fwrite(buf,1,(size_t)(at-buf),f); fputc('.',f); fputs(at+strlen(decimal),f);
    } else fputs(buf,f);
}
static const char *kind_name(mf_kind k)
{
    switch (k) {
    case MF_STOCK: return "stock";
    case MF_FLOW: return "flow";
    case MF_AUX: return "aux";
    case MF_CONSTANT: return "constant";
    case MF_INPUT: return "input";
    case MF_DELAY: return "delay";
    }
    return "unknown";
}
static const char *sign_name(mf_sign s)
{
    switch (s) {
    case MF_SIGN_POSITIVE: return "positive";
    case MF_SIGN_NEGATIVE: return "negative";
    case MF_SIGN_CONDITIONAL: return "conditional";
    case MF_SIGN_ZERO: return "local_zero";
    default: return "unknown";
    }
}
static const char *edge_name(mf_edge_kind k)
{
    switch (k) {
    case MF_EDGE_EXPRESSION: return "expression";
    case MF_EDGE_BALANCE: return "balance";
    case MF_EDGE_HYPOTHESIS: return "hypothesis";
    case MF_EDGE_DELAY: return "delay";
    }
    return "unknown";
}
mf_status mf_export_json(const mf_compiled *c,const mf_causal_graph *g,FILE *f)
{
    if (!c || !c->model || !f) return MF_ERR_ARGUMENT;
    const mf_model *m=c->model;
    if (g) {
        if (g->nodes!=m->count) return MF_ERR_ARGUMENT;
        for (size_t i=0;i<m->count;++i)
            if (strcmp(g->ids[i],m->items[i].spec.id)!=0) return MF_ERR_ARGUMENT;
    }
    fputs("{\"schema\":\"vmar.modelfstc.exchange/0.1\",\"name\":",f);
    json_string(f,m->name); fputs(",\"entities\":[",f);
    for (size_t i=0;i<m->count;++i) {
        const entity *e=&m->items[i];
        if (i) fputc(',',f);
        fputs("{\"id\":",f); json_string(f,e->spec.id);
        fputs(",\"label\":",f); json_string(f,e->spec.label);
        fputs(",\"unit\":",f); json_string(f,e->spec.unit_id);
        fputs(",\"source\":",f); json_string(f,e->spec.source);
        fputs(",\"kind\":",f); json_string(f,kind_name(e->spec.kind));
        fputs(",\"expression\":",f); json_string(f,e->expression);
        fputs(",\"initial\":",f);
        if (e->has_initial) json_number(f,e->initial); else fputs("null",f);
        if (e->spec.kind==MF_FLOW) {
            fputs(",\"origin\":",f); json_string(f,e->origin);
            fputs(",\"destination\":",f); json_string(f,e->destination);
            fprintf(f,",\"signed\":%s,\"origin_factor\":",e->signed_flow?"true":"false");
            json_number(f,e->origin_factor); fputs(",\"destination_factor\":",f);
            json_number(f,e->destination_factor);
        }
        if (e->spec.kind==MF_DELAY) {
            fprintf(f,",\"stages\":%zu,\"tau\":",e->delay_stages);
            json_number(f,e->delay_tau);
        }
        fputc('}',f);
    }
    fputs("],\"hypotheses\":[",f);
    for (size_t i=0;i<m->link_count;++i) {
        const mf_causal_spec *l=&m->links[i];
        if (i) fputc(',',f);
        fputs("{\"source\":",f); json_string(f,l->source_id);
        fputs(",\"target\":",f); json_string(f,l->target_id);
        fputs(",\"sign\":",f); json_string(f,sign_name(l->sign));
        fputs(",\"domain\":",f); json_string(f,l->domain);
        fputs(",\"evidence\":",f); json_string(f,l->evidence);
        fputc('}',f);
    }
    fputs("],\"causal_edges\":",f);
    if (!g) fputs("null",f);
    else {
        fputc('[',f);
        for (size_t i=0;i<g->count;++i) {
            const mf_edge *e=&g->edges[i];
            if (i) fputc(',',f);
            fputs("{\"source\":",f); json_string(f,g->ids[e->source]);
            fputs(",\"target\":",f); json_string(f,g->ids[e->target]);
            fputs(",\"kind\":",f); json_string(f,edge_name(e->kind));
            fputs(",\"sign\":",f); json_string(f,sign_name(e->sign));
            fputs(",\"domain\":",f); json_string(f,e->domain);
            fputs(",\"evidence\":",f); json_string(f,e->evidence);
            fputs(",\"slope_left\":",f);
            if (e->has_slopes) json_number(f,e->slope_left); else fputs("null",f);
            fputs(",\"slope_right\":",f);
            if (e->has_slopes) json_number(f,e->slope_right); else fputs("null",f);
            fputc('}',f);
        }
        fputc(']',f);
    }
    fputs("}\n",f); return finish_export(f);
}
/* Etiquetas DOT con escapes de cadenas. Mermaid restringe caracteres de control
   y sintaxis de etiqueta para evitar que un nombre altere el diagrama. */
static void diagram_label(FILE *f,const char *s,int mermaid)
{
    fputc('"',f);
    if (s) for (const unsigned char *p=(const unsigned char *)s;*p;++p) {
        if (mermaid) {
            if (*p=='"' || *p=='\\' || *p=='[' || *p==']' || *p=='{' || *p=='}' ||
                *p=='<' || *p=='>' || *p=='#' || *p<32) fputc(' ',f);
            else fputc(*p,f);
        } else {
            if (*p=='"' || *p=='\\') fputc('\\',f);
            if (*p=='\n' || *p=='\r') fputs("\\n",f);
            else if (*p>=32) fputc(*p,f);
        }
    }
    fputc('"',f);
}
static const char *edge_mark(mf_sign s)
{
    switch (s) {
    case MF_SIGN_POSITIVE: return "+";
    case MF_SIGN_NEGATIVE: return "-";
    case MF_SIGN_ZERO: return "0";
    case MF_SIGN_CONDITIONAL: return "conditional";
    default: return "?";
    }
}
static mf_status export_causal(const mf_causal_graph *g,FILE *f,int mermaid)
{
    if (!g || !f) return MF_ERR_ARGUMENT;
    fputs(mermaid?"flowchart LR\n":"digraph causal {\n  rankdir=LR;\n",f);
    for (size_t i=0;i<g->nodes;++i) {
        if (mermaid) { fprintf(f,"  n%zu[",i); diagram_label(f,g->ids[i],1); fputs("]\n",f); }
        else { fprintf(f,"  n%zu [label=",i); diagram_label(f,g->ids[i],0); fputs("];\n",f); }
    }
    for (size_t i=0;i<g->count;++i) {
        const mf_edge *e=&g->edges[i];
        if (mermaid) {
            fprintf(f,"  n%zu %s|\"%s %s\"| n%zu\n",e->source,
                e->kind==MF_EDGE_HYPOTHESIS || e->kind==MF_EDGE_DELAY ? "-.->" : "-->",
                edge_mark(e->sign),edge_name(e->kind),e->target);
        } else {
            fprintf(f,"  n%zu -> n%zu [label=\"%s %s\",style=%s];\n",e->source,e->target,
                edge_mark(e->sign),edge_name(e->kind),
                e->kind==MF_EDGE_HYPOTHESIS || e->kind==MF_EDGE_DELAY ? "dashed" : "solid");
        }
    }
    if (!mermaid) fputs("}\n",f);
    return finish_export(f);
}
mf_status mf_export_causal_dot(const mf_causal_graph *g,FILE *f) { return export_causal(g,f,0); }
mf_status mf_export_causal_mermaid(const mf_causal_graph *g,FILE *f) { return export_causal(g,f,1); }

static mf_status export_forrester(const mf_compiled *c,FILE *f,int mermaid)
{
    if (!c || !c->model || !f) return MF_ERR_ARGUMENT;
    const mf_model *m=c->model;
    size_t *deps=calloc(m->count,sizeof(*deps));
    if (!deps) return MF_ERR_MEMORY;
    fputs(mermaid?"flowchart LR\n":"digraph forrester {\n  rankdir=LR;\n",f);
    for (size_t i=0;i<m->count;++i) {
        const entity *e=&m->items[i];
        const char *label=e->spec.label && *e->spec.label ? e->spec.label : e->spec.id;
        if (mermaid) {
            const char *a="[", *b="]";
            if (e->spec.kind==MF_FLOW) { a="{{"; b="}}"; }
            else if (e->spec.kind!=MF_STOCK) { a="(("; b="))"; }
            fprintf(f,"  n%zu%s",i,a); diagram_label(f,label,1); fprintf(f,"%s\n",b);
        } else {
            fprintf(f,"  n%zu [shape=%s,label=",i,e->spec.kind==MF_STOCK?"box":
                e->spec.kind==MF_FLOW?"diamond":e->spec.kind==MF_DELAY?"hexagon":"ellipse");
            diagram_label(f,label,0); fputs("];\n",f);
        }
    }
    for (size_t i=0;i<m->count;++i) {
        const entity *e=&m->items[i];
        if (e->spec.kind==MF_FLOW) {
            const char *ends[2]={e->origin,e->destination};
            for (size_t k=0;k<2;++k) {
                const entity *stock=ends[k] ? find(m,ends[k]) : NULL;
                char endpoint[64];
                if (stock) snprintf(endpoint,sizeof(endpoint),"n%zu",(size_t)(stock-m->items));
                else {
                    snprintf(endpoint,sizeof(endpoint),"boundary%zu_%zu",i,k);
                    if (mermaid) fprintf(f,"  %s((\"Exterior\"))\n",endpoint);
                    else fprintf(f,"  %s [shape=circle,label=\"Exterior\"];\n",endpoint);
                }
                if (mermaid) {
                    if (k==0) fprintf(f,"  %s --> n%zu\n",endpoint,i);
                    else fprintf(f,"  n%zu --> %s\n",i,endpoint);
                } else {
                    if (k==0) fprintf(f,"  %s -> n%zu;\n",endpoint,i);
                    else fprintf(f,"  n%zu -> %s;\n",i,endpoint);
                }
            }
        }
        if (e->spec.kind==MF_AUX || e->spec.kind==MF_FLOW || e->spec.kind==MF_DELAY) {
            size_t count=0;
            mf_status s=mf_dependencies(c,e->spec.id,deps,m->count,&count);
            if (s!=MF_OK) { free(deps); return s; }
            for (size_t j=0;j<count;++j) {
                if (mermaid) fprintf(f,"  n%zu -.-> n%zu\n",deps[j],i);
                else fprintf(f,"  n%zu -> n%zu [style=dashed];\n",deps[j],i);
            }
        }
    }
    free(deps);
    if (!mermaid) fputs("}\n",f);
    return finish_export(f);
}
mf_status mf_export_forrester_dot(const mf_compiled *c,FILE *f) { return export_forrester(c,f,0); }
mf_status mf_export_forrester_mermaid(const mf_compiled *c,FILE *f) { return export_forrester(c,f,1); }

static int xmile_id(const char *s)
{
    if (!s || !((*s>='A' && *s<='Z') || (*s>='a' && *s<='z') || *s=='_')) return 0;
    for (++s;*s;++s)
        if (!((*s>='A' && *s<='Z') || (*s>='a' && *s<='z') ||
              (*s>='0' && *s<='9') || *s=='_')) return 0;
    return 1;
}
static void xml_text(FILE *f,const char *s)
{
    if (!s) return;
    for (;*s;++s) {
        switch (*s) {
        case '&': fputs("&amp;",f); break;
        case '<': fputs("&lt;",f); break;
        case '>': fputs("&gt;",f); break;
        case '"': fputs("&quot;",f); break;
        case '\'': fputs("&apos;",f); break;
        default: fputc((unsigned char)*s,f);
        }
    }
}
static int xml_safe(const char *s)
{
    if (!s) return 1;
    for (;*s;++s) if ((unsigned char)*s<32 && *s!='\n' && *s!='\r' && *s!='\t') return 0;
    return 1;
}
/* Solo aritmética textual común a ambos formatos. */
static int xmile_expression(const char *s)
{
    if (!s || !*s) return 0;
    for (;*s;++s) {
        unsigned char c=(unsigned char)*s;
        if (!((c>='a' && c<='z') || (c>='A' && c<='Z') ||
              (c>='0' && c<='9') || c=='_' || c=='.' || c=='+' || c=='-' ||
              c=='*' || c=='/' || c=='(' || c==')' || c==',' || c==' ')) return 0;
    }
    return 1;
}
mf_status mf_export_xmile(const mf_compiled *c,FILE *f,int *metadata_loss)
{
    return mf_export_xmile_ex(c,f,NULL,metadata_loss);
}
mf_status mf_export_xmile_ex(const mf_compiled *c,FILE *f,
    const mf_xmile_sim_specs *specs,int *metadata_loss)
{
    if (metadata_loss) *metadata_loss=0;
    if (!c || !c->model || !f || !metadata_loss) return MF_ERR_ARGUMENT;
    if (specs && specs->present &&
        (!isfinite(specs->start) || !isfinite(specs->stop) || !isfinite(specs->dt) ||
         specs->stop<=specs->start || specs->dt<=0 ||
         !memchr(specs->method,0,sizeof specs->method) ||
         !memchr(specs->time_units,0,sizeof specs->time_units) ||
         (strcmp(specs->method,"Euler") && strcmp(specs->method,"RK4")) ||
         !*specs->time_units || !xml_safe(specs->time_units) ||
         strpbrk(specs->time_units,"\n\r\t"))) return MF_ERR_ARGUMENT;
    const mf_model *m=c->model;
    if (m->link_count || !xml_safe(m->name) || strpbrk(m->name,"\n\r\t")) return MF_ERR_UNSUPPORTED;
    int loss=0;
    for (size_t i=0;i<m->count;++i) {
        const entity *e=&m->items[i];
        if (!xmile_id(e->spec.id) || !xml_safe(e->spec.unit_id) ||
            e->spec.kind==MF_DELAY || e->spec.kind==MF_INPUT ||
            (e->spec.kind==MF_FLOW && (e->signed_flow || e->origin_factor!=1 || e->destination_factor!=1)) ||
            ((e->spec.kind==MF_FLOW || e->spec.kind==MF_AUX) && !xmile_expression(e->expression)) ||
            ((e->spec.kind==MF_STOCK || e->spec.kind==MF_CONSTANT) && e->expression))
            return MF_ERR_UNSUPPORTED;
        if (!e->spec.label || strcmp(e->spec.label,e->spec.id) || e->spec.source) loss=1;
        /* XMILE representa constantes y auxiliares mediante aux. */
        if (e->spec.kind==MF_AUX && e->expression &&
            strspn(e->expression,"0123456789.eE+- ")==strlen(e->expression))
            return MF_ERR_UNSUPPORTED;
    }
    fputs("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<xmile xmlns=\"http://docs.oasis-open.org/xmile/ns/XMILE/v1.0\" version=\"1.0\">",f);
    if (specs && specs->present) {
        fputs("<sim_specs method=\"",f); xml_text(f,specs->method);
        fputs("\" time_units=\"",f); xml_text(f,specs->time_units);
        fputs("\"><start>",f); json_number(f,specs->start);
        fputs("</start><stop>",f); json_number(f,specs->stop);
        fputs("</stop><dt>",f); json_number(f,specs->dt);
        fputs("</dt></sim_specs>",f);
    }
    fputs("<model name=\"",f);
    xml_text(f,m->name); fputs("\"><variables>",f);
    for (size_t i=0;i<m->count;++i) {
        const entity *e=&m->items[i];
        const char *tag=e->spec.kind==MF_STOCK?"stock":e->spec.kind==MF_FLOW?"flow":"aux";
        fprintf(f,"<%s name=\"",tag); xml_text(f,e->spec.id); fputs("\"><eqn>",f);
        if (e->spec.kind==MF_STOCK || e->spec.kind==MF_CONSTANT) json_number(f,e->initial);
        else xml_text(f,e->expression);
        fputs("</eqn><units>",f); xml_text(f,e->spec.unit_id); fputs("</units>",f);
        if (e->spec.kind==MF_STOCK) for (size_t j=0;j<m->count;++j) {
            const entity *flow=&m->items[j];
            if (flow->spec.kind!=MF_FLOW) continue;
            if (flow->destination && !strcmp(flow->destination,e->spec.id)) {
                fputs("<inflow>",f); xml_text(f,flow->spec.id); fputs("</inflow>",f);
            }
            if (flow->origin && !strcmp(flow->origin,e->spec.id)) {
                fputs("<outflow>",f); xml_text(f,flow->spec.id); fputs("</outflow>",f);
            }
        }
        fprintf(f,"</%s>",tag);
    }
    fputs("</variables></model></xmile>\n",f);
    *metadata_loss=loss;
    return finish_export(f);
}

mf_status mf_family_balance(const mf_compiled *c,const char *base,
    const double *rates,size_t nr,double *out,size_t capacity,size_t *written)
{
    if (!c || !base || !written || (!out && capacity)) return MF_ERR_ARGUMENT;
    size_t ns=0,nf=0;
    mf_status st=mf_balance_shape(c,&ns,&nf);
    if (st!=MF_OK) return st;
    if (nr!=nf || (nf && !rates)) return MF_ERR_ARGUMENT;
    size_t n=0;
    for (size_t i=0;i<c->model->count;++i) {
        const entity *e=&c->model->items[i];
        if (e->family.rank && !strcmp(e->family.base,base)) {
            if (e->spec.kind!=MF_STOCK) return MF_ERR_ARGUMENT;
            ++n;
        }
    }
    if (!n) return MF_ERR_REFERENCE;
    *written=n;
    if (!out) return MF_OK;
    if (capacity<n) return MF_ERR_ARGUMENT;
    double *dx=malloc(ns*sizeof(*dx)), *tmp=malloc(n*sizeof(*tmp));
    if (!dx || !tmp) { free(dx); free(tmp); return MF_ERR_MEMORY; }
    st=mf_balance_evaluate(c,rates,nr,dx,ns);
    if (st==MF_OK) {
        size_t j=0;
        for (size_t i=0;i<ns;++i) {
            entity *e=find(c->model,mf_balance_stock_id(c,i));
            if (e && e->family.rank && !strcmp(e->family.base,base)) tmp[j++]=dx[i];
        }
        if (j!=n) st=MF_ERR_REFERENCE;
        else memcpy(out,tmp,n*sizeof(*out));
    }
    free(dx); free(tmp); return st;
}
