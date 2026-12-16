#include <assert.h>
#include <stdio.h>
#include "../vna_modules/dt_h4_solt_store.h"
static dt_h4_record a;
static uint32_t band(uint32_t f){return f<=10405?0:f<=10406?1:2;}
static uint32_t two_bands(uint32_t f){return f<=10405?0:1;}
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
  /* Exact grid knots, including rounding down; no off-by-one at calibration knots. */
  const uint32_t starts[]={10000,1500000,45000000,800000000},ends[]={10142,31000000,475000000,1000000000};
  for(unsigned r=0;r<4;r++)for(unsigned k=0;k<DT_H4_SOL_POINTS;k++){uint32_t f=dt_h4_grid(starts[r],ends[r],k);assert(dt_h4_grid_left(starts[r],ends[r],f)==k);}
  dt_h4_interp k;
  assert(dt_h4_interp_at(10000,11420,10403,two_bands,&k)&&k.i==39&&k.j==40&&k.t>1);
  assert(dt_h4_interp_at(10000,11420,10407,two_bands,&k)&&k.i==41&&k.j==42&&k.t<0);
  assert(!dt_h4_interp_at(10000,11420,10406,band,&k)); // no samples in narrow harmonic regime
  assert(dt_h4_interp_at(10000,11420,10400,band,&k)&&k.i==40&&k.j==40&&k.t==0);
  assert(dt_h4_interp_at(10000,11420,12000,band,&k)&&k.i==142&&k.j==142);
  dt_solt_point p={dt_c(1,0),dt_c(-1,0),dt_c(0,0),dt_c(.02f,0),dt_c(.02f,0),dt_c(.08f,0),dt_c(1.02f,0)};
  assert(dt_h4_point_valid(&p));dt_solt_point bad=p;bad.shorted=bad.open;assert(!dt_h4_sol_valid(&bad)&&!dt_h4_point_valid(&bad));
  bad=p;bad.load=bad.open;assert(!dt_h4_sol_valid(&bad));bad=p;bad.thru_tx=dt_c(.02f,0);assert(!dt_h4_point_valid(&bad));
  bad=p;bad.thru_tx=dt_c(.02f,1e-11f);assert(!dt_h4_point_valid(&bad));
  bad=p;bad.open_tx=dt_nan();assert(!dt_h4_point_valid(&bad));bad=p;bad.thru_rx=dt_c(INFINITY,0);assert(!dt_h4_point_valid(&bad));
  memset(a,0,sizeof a);
  for(unsigned j=0;j<DT_H4_SOL_POINTS;j++){
    assert(dt_h4_capture_point(a,H4_OPEN,j,p.open,p.open_tx));
    assert(!dt_h4_capture_point(a,H4_SHORT,j,p.open,p.short_tx));
    assert(dt_h4_capture_point(a,H4_SHORT,j,p.shorted,p.short_tx));
    assert(!dt_h4_capture_point(a,H4_LOAD,j,p.open,dt_nan()));
    assert(dt_h4_capture_point(a,H4_LOAD,j,p.load,dt_nan()));
    assert(!dt_h4_capture_point(a,H4_THRU_TX,j,p.thru_rx,p.open_tx));
    assert(dt_h4_capture_point(a,H4_THRU_TX,j,p.thru_rx,p.thru_tx));
    dt_solt_point r=dt_h4_point(a,j,j,0);
    assert(dt_h4_point_valid(&r));
  }
  puts("H4 SOLT packed layout, shared acquisition, exact rounded grid, degeneracy and THRU rejection; legacy format unchanged");
}
