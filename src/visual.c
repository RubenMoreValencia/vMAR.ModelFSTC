#include "vmar_modelfstc/visual.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static const char *const fills[]={"#DBEAFE","#FFEDD5","#DCFCE7","#EDE9FE","#FEF3C7","#FCE7F3"};
static const char *const strokes[]={"#2563EB","#C2410C","#15803D","#7C3AED","#A16207","#BE185D"};
static const char *const kinds[]={"Stock","Flujo","Auxiliar","Constante","Entrada","Retardo"};
static const char *const shapes[]={"box","diamond","ellipse","hexagon","parallelogram","box"};
static const char *const lefts[]={"[","{","([","{{","[/","("};
static const char *const rights[]={"]","}","])","}}","/] ",")"};
void mf_visual_options_default(mf_visual_options *o)
{ if (o) *o=(mf_visual_options){0,1,1,1,0}; }

/* DOT usa cadenas entre comillas. Mermaid admite entidades #NN; en etiquetas. */
static void quoted(FILE *f,const char *s,int mmd)
{
    fputc('"',f);
    for (;s && *s;++s) {
        unsigned char c=(unsigned char)*s;
        if (mmd && (c=='"' || c=='#' || c=='&' || c=='<' || c=='>' || c=='[' || c==']' || c=='\\'))
            fprintf(f,"#%u;",(unsigned)c);
        else if (!mmd && (c=='"' || c=='\\')) { fputc('\\',f); fputc(c,f); }
        else if (c=='\n' || c=='\r') fputs(mmd ? " · " : "\\n",f);
        else if (c>=32) fputc(c,f);
    }
    fputc('"',f);
}
static const char *sign_name(mf_sign s)
{
    switch (s) {
    case MF_SIGN_POSITIVE: return "+";
    case MF_SIGN_NEGATIVE: return "-";
    case MF_SIGN_ZERO: return "0";
    case MF_SIGN_CONDITIONAL: return "±";
    default: return "?";
    }
}
static const char *sign_color(mf_sign s)
{
    return s==MF_SIGN_POSITIVE ? "#15803D" : s==MF_SIGN_NEGATIVE ? "#DC2626" :
           s==MF_SIGN_CONDITIONAL ? "#7C3AED" : "#64748B";
}
static int visible(const mf_entity_spec *e,const mf_visual_options *o)
{ return e && (!o->compact || e->kind!=MF_CONSTANT); }
static void node(FILE *f,size_t i,const mf_entity_spec *e,const mf_visual_options *o,
                 const double *values,int mmd)
{
    char label[1024];
    const char *name=e->label && *e->label ? e->label : e->id;
    int k=(int)e->kind;
    if (k<0 || k>5) k=2;
    int n=strcmp(name,e->id) ?
        snprintf(label,sizeof(label),"%s (%s) [%s]",name,e->id,kinds[k]) :
        snprintf(label,sizeof(label),"%s [%s]",name,kinds[k]);
    if (n<0) return;
    size_t used=(size_t)n<sizeof(label)?(size_t)n:sizeof(label)-1;
    if (o->show_values && values && isfinite(values[i]))
        used+=(size_t)snprintf(label+used,sizeof(label)-used,"\n%.6g",values[i]);
    if (used<sizeof(label) && o->show_units && e->unit_id && *e->unit_id)
        (void)snprintf(label+used,sizeof(label)-used," · %s",e->unit_id);
    if (mmd) {
        fprintf(f,"  n%zu%s",i,lefts[k]); quoted(f,label,1);
        fprintf(f,"%s\n  class n%zu kind%d;\n",rights[k],i,k);
    } else {
        fprintf(f,"  n%zu [shape=%s,style=\"%s\",fillcolor=\"%s\",color=\"%s\",label=",
            i,shapes[k],k==5?"rounded,filled":"filled",fills[k],strokes[k]);
        quoted(f,label,0); fputs("];\n",f);
    }
}
static void edge(FILE *f,size_t a,size_t b,int mmd,int dashed,const char *label,const char *color)
{
    if (mmd) {
        fprintf(f,"  n%zu %s",a,dashed?"-.->":"-->");
        if (label && *label) { fputc('|',f); quoted(f,label,1); fputc('|',f); }
        fprintf(f," n%zu\n",b);
    } else {
        fprintf(f,"  n%zu -> n%zu [style=%s,color=\"%s\"",a,b,dashed?"dashed":"solid",color);
        if (label && *label) { fputs(",label=",f); quoted(f,label,0); }
        fputs("];\n",f);
    }
}
static mf_status render(const mf_compiled *m,const mf_causal_graph *g,int causal,
    mf_visual_format fmt,const mf_visual_options *opt,const double *values,size_t count,FILE *f)
{
    if (!m || !f || (fmt!=MF_VIS_DOT && fmt!=MF_VIS_MERMAID) || (causal && !g)) return MF_ERR_ARGUMENT;
    size_t n=mf_compiled_entity_count(m);
    if ((values && count!=n) || (!values && count)) return MF_ERR_ARGUMENT;
    if (causal) {
        if (mf_causal_node_count(g)!=n) return MF_ERR_ARGUMENT;
        for (size_t i=0;i<n;++i) {
            const char *id=mf_causal_node_id(g,i);
            const mf_entity_spec *e=mf_compiled_entity_at(m,i);
            if (!id || !e || strcmp(id,e->id)) return MF_ERR_ARGUMENT;
        }
    }
    mf_visual_options defaults;
    mf_visual_options_default(&defaults);
    const mf_visual_options *o=opt?opt:&defaults;
    int mmd=fmt==MF_VIS_MERMAID;
    fputs(mmd?"flowchart LR\n":"digraph model {\n  rankdir=LR;\n  bgcolor=\"white\";\n",f);
    if (mmd) for (int k=0;k<6;++k)
        fprintf(f,"  classDef kind%d fill:%s,stroke:%s,color:#172554;\n",k,fills[k],strokes[k]);
    for (size_t i=0;i<n;++i) {
        const mf_entity_spec *e=mf_compiled_entity_at(m,i);
        if (visible(e,o)) node(f,i,e,o,values,mmd);
    }
    if (causal) {
        size_t edge_index=0;
        for (size_t i=0;i<mf_causal_edge_count(g);++i) {
            const mf_edge *e=mf_causal_edge_at(g,i);
            if (!e || e->source>=n || e->target>=n) return MF_ERR_ARGUMENT;
            if (!visible(mf_compiled_entity_at(m,e->source),o) ||
                !visible(mf_compiled_entity_at(m,e->target),o)) continue;
            int dashed=e->kind==MF_EDGE_HYPOTHESIS || e->kind==MF_EDGE_DELAY;
            const char *kind=e->kind==MF_EDGE_HYPOTHESIS?"hipotesis":
                e->kind==MF_EDGE_DELAY?"retardo":e->kind==MF_EDGE_BALANCE?"balance":"expresion";
            char label[64];
            snprintf(label,sizeof(label),"%s%s%s",o->show_signs?sign_name(e->sign):"",
                     o->show_signs?" ":"",kind);
            edge(f,e->source,e->target,mmd,dashed,label,sign_color(e->sign));
            if (mmd) fprintf(f,"  linkStyle %zu stroke:%s,stroke-width:2px;\n",edge_index,sign_color(e->sign));
            ++edge_index;
        }
    } else {
        size_t *deps=calloc(n?n:1,sizeof(*deps));
        if (!deps) return MF_ERR_MEMORY;
        for (size_t i=0;i<n;++i) {
            const mf_entity_spec *e=mf_compiled_entity_at(m,i);
            if (e->kind!=MF_FLOW) continue;
            const char *origin=NULL,*dest=NULL;
            mf_status st=mf_compiled_flow_ends(m,e->id,&origin,&dest);
            if (st!=MF_OK) { free(deps); return st; }
            const char *ends[2]={origin,dest};
            for (int side=0;side<2;++side) {
                size_t j=0;
                if (ends[side]) {
                    while (j<n && strcmp(mf_compiled_entity_at(m,j)->id,ends[side])) ++j;
                    if (j==n) { free(deps); return MF_ERR_REFERENCE; }
                    if (side) edge(f,i,j,mmd,0,"","#475569");
                    else edge(f,j,i,mmd,0,"","#475569");
                } else if (mmd) {
                    fprintf(f,"  b%zu_%d((\"Exterior\"))\n",i,side);
                    if (!side) fprintf(f,"  b%zu_%d --> n%zu\n",i,side,i);
                    else fprintf(f,"  n%zu --> b%zu_%d\n",i,i,side);
                } else {
                    fprintf(f,"  b%zu_%d [shape=circle,style=filled,fillcolor=\"#F1F5F9\",label=\"Exterior\"];\n",i,side);
                    if (!side) fprintf(f,"  b%zu_%d -> n%zu;\n",i,side,i);
                    else fprintf(f,"  n%zu -> b%zu_%d;\n",i,i,side);
                }
            }
        }
        for (size_t i=0;i<n;++i) {
            const mf_entity_spec *e=mf_compiled_entity_at(m,i);
            if (e->kind!=MF_AUX && e->kind!=MF_FLOW && e->kind!=MF_DELAY) continue;
            size_t nd=0;
            mf_status st=mf_dependencies(m,e->id,deps,n,&nd);
            if (st!=MF_OK) { free(deps); return st; }
            for (size_t j=0;j<nd;++j)
                if (visible(mf_compiled_entity_at(m,deps[j]),o))
                    edge(f,deps[j],i,mmd,1,"","#64748B");
        }
        free(deps);
    }
    if (o->show_legend) {
        for (int k=0;k<6;++k) {
            if (o->compact && k==MF_CONSTANT) continue;
            if (mmd) fprintf(f,"  legend%d[\"%s\"]\n  class legend%d kind%d;\n",k,kinds[k],k,k);
            else fprintf(f,"  legend%d [shape=box,style=filled,fillcolor=\"%s\",color=\"%s\",label=\"%s\"];\n",k,fills[k],strokes[k],kinds[k]);
        }
    }
    if (!mmd) fputs("}\n",f);
    return ferror(f)?MF_ERR_IO:MF_OK;
}
mf_status mf_visual_forrester(const mf_compiled *m,mf_visual_format fmt,const mf_visual_options *o,
    const double *v,size_t n,FILE *f)
{ return render(m,NULL,0,fmt,o,v,n,f); }
mf_status mf_visual_causal(const mf_compiled *m,const mf_causal_graph *g,mf_visual_format fmt,
    const mf_visual_options *o,const double *v,size_t n,FILE *f)
{ return render(m,g,1,fmt,o,v,n,f); }
mf_status mf_visual_write_path(const mf_compiled *m,const mf_causal_graph *g,mf_visual_format fmt,
    const mf_visual_options *o,const double *v,size_t n,const char *path)
{
    if (!path) return MF_ERR_ARGUMENT;
    FILE *f=fopen(path,"wb");
    if (!f) return MF_ERR_IO;
    mf_status st=g?mf_visual_causal(m,g,fmt,o,v,n,f):mf_visual_forrester(m,fmt,o,v,n,f);
    if (fclose(f) && st==MF_OK) st=MF_ERR_IO;
    return st;
}
