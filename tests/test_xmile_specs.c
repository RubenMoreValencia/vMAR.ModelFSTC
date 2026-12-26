#include "vmar_modelfstc/xmile.h"
#include "vmar_modelfstc/delay.h"
#include <assert.h>
#include <math.h>
#include <string.h>

int main(int argc,char **argv)
{
    assert(argc==2);
    FILE *f=fopen(argv[1],"rb");assert(f);
    mf_model *m=NULL,*round=NULL;mf_compiled *a=NULL,*b=NULL;
    mf_xmile_sim_specs specs={0},again={0};
    assert(mf_import_xmile_ex(f,&m,&specs)==MF_OK);fclose(f);
    assert(specs.present && specs.start==0 && specs.stop==10 && specs.dt==0.25);
    assert(!strcmp(specs.method,"RK4") && !strcmp(specs.time_units,"Days"));
    assert(mf_compile(m,&a)==MF_OK);
    f=tmpfile();assert(f);int loss=0;
    assert(mf_export_xmile_ex(a,f,&specs,&loss)==MF_OK);
    rewind(f);assert(mf_import_xmile_ex(f,&round,&again)==MF_OK);fclose(f);
    assert(again.present && again.dt==specs.dt && again.stop==specs.stop);
    assert(mf_compile(round,&b)==MF_OK);
    double x[1]={5},u[3]={0},da[1],db[1];
    assert(mf_dynamic_field(a,x,1,u,3,da,1)==MF_OK);
    assert(mf_dynamic_field(b,x,1,u,3,db,1)==MF_OK);
    assert(fabs(da[0]+1)<1e-12 && fabs(da[0]-db[0])<1e-12);
    specs.dt=-1;f=tmpfile();assert(f);
    assert(mf_export_xmile_ex(a,f,&specs,&loss)==MF_ERR_ARGUMENT);
    assert(ftell(f)==0);fclose(f);
    mf_compiled_destroy(a);mf_compiled_destroy(b);
    mf_model_destroy(m);mf_model_destroy(round);
    const char *bad[]={
      "<sim_specs method='RK4' time_units='Days'><start>0</start><stop>1</stop><dt>0</dt></sim_specs>",
      "<sim_specs method='RK4' time_units='Days'><start>0</start><stop>1</stop></sim_specs>",
      "<sim_specs method='Unknown' time_units='Days'><start>0</start><stop>1</stop><dt>1</dt></sim_specs>"
    };
    for (size_t i=0;i<sizeof(bad)/sizeof(bad[0]);++i) {
        f=tmpfile();assert(f);
        fprintf(f,"<xmile xmlns='http://docs.oasis-open.org/xmile/ns/XMILE/v1.0' version='1.0'>%s"
          "<model name='M'><variables><stock name='X'><eqn>1</eqn><units>kg</units></stock>"
          "</variables></model></xmile>",bad[i]);
        rewind(f);m=NULL;assert(mf_import_xmile_ex(f,&m,&specs)!=MF_OK && !m && !specs.present);
        fclose(f);
    }
    return 0;
}
