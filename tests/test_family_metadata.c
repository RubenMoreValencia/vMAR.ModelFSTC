#include "vmar_modelfstc/import.h"
#include "vmar_modelfstc/family.h"
#include <assert.h>
#include <math.h>
#include <string.h>
int main(int argc,char **argv)
{
    assert(argc==2);
    mf_model *m=NULL;
    mf_compiled *c=NULL;
    mf_error_info err;
    FILE *input=fopen(argv[1],"r"); assert(input);
    assert(mf_import_json_ex(input,&m,&err)==MF_OK); fclose(input);
    assert(mf_compile(m,&c)==MF_OK);
    mf_model_destroy(m);
    size_t members=0;
    for (size_t i=0;i<mf_compiled_entity_count(c);++i) {
        mf_family_member f;
        const mf_entity_spec *e=mf_compiled_entity_at(c,i);
        if (!strcmp(e->id,"K")) {
            assert(mf_compiled_family_at(c,i,&f)==MF_ERR_REFERENCE); continue;
        }
        assert(mf_compiled_family_at(c,i,&f)==MF_OK);
        assert(f.rank==2);
        assert(!strcmp(f.dimension[0],"Producto"));
        assert(!strcmp(f.dimension[1],"Region"));
        assert(f.index[0]==f.ordinal/2 && f.index[1]==f.ordinal%2);
        assert(!strcmp(f.label[0],f.index[0]?"Mango":"Uva"));
        assert(!strcmp(f.label[1],f.index[1]?"Norte":"Piura"));
        ++members;
    }
    assert(members==8);
    double rates[4]={10,20,30,40},out[4]={123,123,123,123};
    size_t n=0;
    assert(mf_family_balance(c,"Inventario",rates,4,NULL,0,&n)==MF_OK && n==4);
    assert(mf_family_balance(c,"Inventario",rates,4,out,3,&n)==MF_ERR_ARGUMENT);
    for (size_t i=0;i<4;++i) assert(out[i]==123);
    assert(mf_family_balance(c,"Inventario",rates,4,out,4,&n)==MF_OK);
    for (size_t i=0;i<4;++i) assert(fabs(out[i]+rates[i])<1e-12);
    assert(mf_family_balance(c,"Salida",rates,4,out,4,&n)==MF_ERR_ARGUMENT);
    assert(mf_family_balance(c,"Inexistente",rates,4,out,4,&n)==MF_ERR_REFERENCE);
    mf_compiled_destroy(c);
    return 0;
}
