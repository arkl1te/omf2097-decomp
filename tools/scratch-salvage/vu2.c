#include <libopenmpt/libopenmpt.h>
#include <stdio.h>
#include <stdlib.h>
#include "wrap.h"
int main(int c,char**v){FILE*f=fopen(v[1],"rb");fseek(f,0,2);long n=ftell(f);rewind(f);char*d=malloc(n);fread(d,1,n,f);if(getenv("WRAP"))psm_wrap_offsets((uint8_t*)d,n);
openmpt_module*m=openmpt_module_create_from_memory2(d,n,0,0,0,0,0,0,0);
int ord=atoi(v[2]),ch=atoi(v[3]);openmpt_module_set_position_order_row(m,ord,0);
float buf[2*512];int lastrow=-1;float mx=0;
while(openmpt_module_get_current_order(m)==ord){openmpt_module_read_interleaved_float_stereo(m,44100,512,buf);
 int r=openmpt_module_get_current_row(m);float vu=openmpt_module_get_current_channel_vu_mono(m,ch);
 if(r!=lastrow){if(lastrow>=0)printf("%02d %.3f\n",lastrow,mx);mx=0;lastrow=r;} if(vu>mx)mx=vu;}
}
