#include <assert.h>
#include <stdio.h>
#include "../vna_modules/dt_h4_solt_store.h"
static dt_h4_record a;
int main(void){
  assert(sizeof a==8040);
  unsigned char used[1005]={0};
  for(unsigned t=0;t<H4_TERM_COUNT;t++)for(unsigned k=0;k<DT_H4_SOL_POINTS;k++){
    unsigned j=dt_h4_index(t,k);assert(j<1005&&!used[j]);used[j]=1;
    dt_h4_set(a,t,k,dt_c(t*1000+k,-(float)(t*1000+k)));
  }
  for(unsigned t=0;t<H4_TERM_COUNT;t++)for(unsigned k=0;k<DT_H4_SOL_POINTS;k++){
    dt_cpx z=dt_h4_get(a,t,k);assert(z.re==t*1000+k&&z.im==-(float)(t*1000+k));
  }
  dt_cpx z=dt_h4_lerp(a,H4_THRU_RX,10,11,.25f);assert(z.re==6010.25f&&z.im==-6010.25f);
  assert(dt_h4_record_header(DT_H4_SOLT_MAGIC,0x090f,143,1000,2000));
  assert(!dt_h4_record_header(DT_H4_SOLT_MAGIC,0x0907,143,1000,2000));
  assert(!dt_h4_record_header(DT_H4_SOLT_MAGIC,0x090f,201,1000,2000));
  assert(!dt_h4_record_header(DT_H4_SOLT_MAGIC,0x090f,143,2000,1000));
  assert(!dt_h4_record_header(0x434f4e54,0x090f,143,1000,2000));
  assert(dt_h4_record_header(0x434f4e54,0x0161,201,1000,2000));
  puts("H4 SOLT packed layout: 1001 distinct complex observations; legacy format unchanged");
}
