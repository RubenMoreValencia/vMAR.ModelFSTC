#include "vmar_modelfstc/family.h"
#include "vmar_modelfstc/delay.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct { mf_model *model; size_t calls; } context;
static mf_status add_stock(const char *id,const char *expr,const size_t *ix,
                           size_t rank,size_t ordinal,void *user)
{
    context *c=user;
    assert(!expr && rank==2 && ordinal==c->calls);
    assert(ix[0]==ordinal/2 && ix[1]==ordinal%2);
    ++c->calls;
    mf_entity_spec s={id,id,"kg",NULL,MF_STOCK};
    mf_status st=mf_add_entity(c->model,&s);
    return st==MF_OK ? mf_set_initial(c->model,id,100.+(double)ordinal) : st;
}
static mf_status add_flow(const char *id,const char *expr,const size_t *ix,
                          size_t rank,size_t ordinal,void *user)
{
    (void)ix;(void)rank;(void)ordinal;
    context *c=user;
    mf_entity_spec s={id,id,"kg/d",NULL,MF_FLOW};
    mf_status st=mf_add_entity(c->model,&s);
    if (st!=MF_OK) return st;
    st=mf_set_expression(c->model,id,expr);
    if (st!=MF_OK) return st;
    char origin[MF_FAMILY_ID_CAPACITY];
    int n=snprintf(origin,sizeof origin,"Inventario%s",id+strlen("Salida"));
    assert(n>0 && (size_t)n<sizeof origin);
    mf_flow_spec flow={id,origin,NULL,0};
    return mf_bind_flow(c->model,&flow);
}
static mf_status stop(const char *id,const char *expr,const size_t *ix,
                      size_t rank,size_t ordinal,void *user)
{
    (void)id;(void)expr;(void)ix;(void)rank;(void)ordinal;(void)user;
    return MF_ERR_IO;
}
int main(void)
{
    const char *products[]={"Uva","Mango"}, *regions[]={"Piura","Norte"};
    mf_dimension dims[]={{"Producto",products,2},{"Region",regions,2}};
    mf_model *m=NULL; assert(mf_model_create("Familias",&m)==MF_OK);
    context c={m,0};
    assert(mf_family_expand("Inventario",dims,2,NULL,add_stock,&c)==MF_OK);
    assert(c.calls==4);
    assert(mf_family_expand("Salida",dims,2,"0.1 * {Inventario}",add_flow,&c)==MF_OK);
    assert(mf_family_expand("X",dims,2,"{X",stop,NULL)==MF_ERR_EXPRESSION);
    assert(mf_family_expand("X",dims,2,NULL,stop,NULL)==MF_ERR_IO);
    const char *bad[]={"Uva","Uva"};
    mf_dimension duplicate={"Producto",bad,2};
    assert(mf_family_expand("X",&duplicate,1,NULL,stop,NULL)==MF_ERR_DUPLICATE);
    assert(mf_family_expand("X",dims,0,NULL,stop,NULL)==MF_ERR_ARGUMENT);
    mf_compiled *compiled=NULL;
    assert(mf_compile(m,&compiled)==MF_OK);
    size_t states=0, entities=0;
    assert(mf_dynamic_shape(compiled,&states,&entities)==MF_OK && states==4 && entities==8);
    double x[4], dx[4], external[8]={0};
    assert(mf_dynamic_initial(compiled,x,4)==MF_OK);
    assert(mf_dynamic_field(compiled,x,4,external,8,dx,4)==MF_OK);
    for (size_t j=0;j<4;++j) assert(fabs(dx[j]+0.1*x[j])<1e-12);
    mf_compiled_destroy(compiled);mf_model_destroy(m);
    return 0;
}
