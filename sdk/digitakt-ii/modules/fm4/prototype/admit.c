// SPDX-License-Identifier: GPL-3.0-or-later
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "machine-packages.c"
volatile uint32_t dt2_fx_ready;
const struct dt2_machine *const core_machines[DT2_MACHINE_COUNT] = {0};
int main(int argc, char **argv){
 static uint8_t bytes[150000];
 assert(argc==2 || argc==3);
 FILE *f=fopen(argv[1],"rb"); assert(f);
 size_t n=fread(bytes,1,sizeof bytes,f); fclose(f);
 assert(n>96 && !memcmp(bytes,"MWRM\0\11\0\0",8));
 struct runtime_dsp d={0};
 d.image=bytes+96; d.image_bytes=read32(bytes+8);
 assert(n==96+d.image_bytes+4*read32(bytes+16));
 d.module=read32(bytes+28); d.requires=read32(bytes+76)>>16;
 for(unsigned i=0;i<RUNTIME_HOOKS;i++) d.hook_offset[i]=i<4?read32(bytes+80+4*i):RUNTIME_NONE;
 assert(dt2_player_slot(d.module)==3);
 if(argc==3){assert(dt2_player_admit(&d)!=RUNTIME_OK);puts("PASS obsolete FM4 rejected");return 0;}
 assert(dt2_player_admit(&d)==RUNTIME_OK);
 assert(dt2_player_wire_type(10)==0);
 dt2_fx_ready=1u<<(DT2_FX_SLOTS+2);
 assert(dt2_player_wire_type(10)==10);
 for(unsigned i=0;i<7;i++)assert(dt2_player_wire_type(i)==i);
 assert(dt2_player_slot(0x7ddd6c41u)==1 && dt2_player_slot(0x98605138u)==2);
 assert(dt2_player_wire_type(8)==0 && dt2_player_wire_type(9)==0);
 dt2_fx_ready=7u<<DT2_FX_SLOTS;
 for(unsigned i=8;i<=10;i++)assert(dt2_player_wire_type(i)==i);
 d.module=0x7ddd6c41u;
 assert(dt2_player_admit(&d)!=RUNTIME_OK);
 puts("PASS private slot, admission, ready gate, stock IDs, conflicting package refusal");
}
