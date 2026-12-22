#include <libopenmpt/libopenmpt.h>
#include <stdio.h>
#include <stdlib.h>
#include "wrap.h"
static void lg(const char *m, void *u){(void)u;fprintf(stderr,"LOG: %s\n",m);}
int main(int c,char**v){FILE*f=fopen(v[1],"rb");fseek(f,0,2);long n=ftell(f);rewind(f);char*d=malloc(n);fread(d,1,n,f);psm_wrap_offsets((uint8_t*)d,n);
openmpt_module*m=openmpt_module_create_from_memory2(d,n,lg,0,0,0,0,0,0);
int no=openmpt_module_get_num_orders(m),ch=openmpt_module_get_num_channels(m);
printf("orders:");for(int o=0;o<no;o++)printf(" %d",openmpt_module_get_order_pattern(m,o));printf("\n");
for(int s=0;s<openmpt_module_get_num_samples(m);s++){const char*nm=openmpt_module_get_sample_name(m,s);printf("smp%d %s\n",s+1,nm);}
int np=openmpt_module_get_num_patterns(m);
for(int p=0;p<np;p++){int r=openmpt_module_get_pattern_num_rows(m,p);printf("== pat %d rows %d\n",p,r);
for(int i=0;i<r;i++){printf("%02d",i);for(int k=0;k<ch;k++){const char*s=openmpt_module_format_pattern_row_channel(m,p,i,k,0,1);printf("|%s",s);openmpt_free_string(s);}printf("\n");}}
}
