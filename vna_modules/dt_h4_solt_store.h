/* GPL-3.0-or-later. H4 versioned, lossless raw forward SOLT record.
 * Retain the existing 5 x 201 complex-float array and flash slot geometry.
 * 143 x 7 = 1001 complex points, leaving four unused complex entries.
 * First five groups retain native LOAD/OPEN/SHORT/THRU/ISOLN offsets
 * for the calibration wizard's raw-standard checks.
 */
#ifndef DT_H4_SOLT_STORE_H
#define DT_H4_SOLT_STORE_H
#include "dt_solt_math.h"
#define DT_H4_SOL_POINTS 143
#define DT_H4_RECORD_ROWS 5
#define DT_H4_RECORD_COLS 201
#define DT_H4_SOLT_FLAG 0x0800u
#define DT_H4_SOLT_MAGIC 0x534f4c54u
#define DT_H4_SOLT_REQUIRED 0x010fu
enum { H4_LOAD, H4_OPEN, H4_SHORT, H4_THRU_TX, H4_OPEN_TX, H4_SHORT_TX, H4_THRU_RX, H4_TERM_COUNT };
typedef float dt_h4_record[DT_H4_RECORD_ROWS][DT_H4_RECORD_COLS][2];
_Static_assert(H4_TERM_COUNT * DT_H4_SOL_POINTS <= DT_H4_RECORD_ROWS * DT_H4_RECORD_COLS,"SOLT must fit legacy buffer");
static inline unsigned dt_h4_index(unsigned term,unsigned k){
  return term<5 ? term*DT_H4_RECORD_COLS+k :
    ((term-5)*DT_H4_SOL_POINTS+k)/(DT_H4_RECORD_COLS-DT_H4_SOL_POINTS)*DT_H4_RECORD_COLS+
    DT_H4_SOL_POINTS+((term-5)*DT_H4_SOL_POINTS+k)%(DT_H4_RECORD_COLS-DT_H4_SOL_POINTS);
}
static inline dt_cpx dt_h4_get(const dt_h4_record a,unsigned term,unsigned k){
  unsigned j=dt_h4_index(term,k);
  return dt_c(a[j/DT_H4_RECORD_COLS][j%DT_H4_RECORD_COLS][0],a[j/DT_H4_RECORD_COLS][j%DT_H4_RECORD_COLS][1]);
}
static inline void dt_h4_set(dt_h4_record a,unsigned term,unsigned k,dt_cpx z){
  unsigned j=dt_h4_index(term,k);
  a[j/DT_H4_RECORD_COLS][j%DT_H4_RECORD_COLS][0]=z.re;
  a[j/DT_H4_RECORD_COLS][j%DT_H4_RECORD_COLS][1]=z.im;
}
static inline dt_cpx dt_h4_lerp(const dt_h4_record a,unsigned term,unsigned i,unsigned j,float t){
  dt_cpx x=dt_h4_get(a,term,i);
  if(i==j)return x;
  return dt_add(x,dt_scale(dt_sub(dt_h4_get(a,term,j),x),t));
}
static inline dt_solt_point dt_h4_point(const dt_h4_record a,unsigned i,unsigned j,float t){
  dt_solt_point p={dt_h4_lerp(a,H4_OPEN,i,j,t),dt_h4_lerp(a,H4_SHORT,i,j,t),
    dt_h4_lerp(a,H4_LOAD,i,j,t),dt_h4_lerp(a,H4_OPEN_TX,i,j,t),dt_h4_lerp(a,H4_SHORT_TX,i,j,t),
    dt_h4_lerp(a,H4_THRU_RX,i,j,t),dt_h4_lerp(a,H4_THRU_TX,i,j,t)};
  return p;
}
static inline int dt_h4_record_header(uint32_t magic,unsigned status,unsigned n,uint32_t lo,uint32_t hi){
  if(magic==DT_H4_SOLT_MAGIC)return (status&(DT_H4_SOLT_FLAG|DT_H4_SOLT_REQUIRED))==(DT_H4_SOLT_FLAG|DT_H4_SOLT_REQUIRED)&&n==DT_H4_SOL_POINTS&&lo<hi;
  return !(status&DT_H4_SOLT_FLAG);
}
/* Same absolute squared-separation and leakage-subtracted THRU floor as
 * SAA-2N dt_cal_check/tx_thru_usable. A unity replay alone is tautological. */
static inline int dt_h4_usable(dt_cpx z){
  float q=dt_norm(z);return dt_solt_cfinite(z)&&dt_solt_finite(q)&&q>1e-20f;
}
static inline int dt_h4_sol_valid(const dt_solt_point *p){
  return dt_h4_usable(dt_sub(p->open,p->shorted))&&dt_h4_usable(dt_sub(p->open,p->load))&&dt_h4_usable(dt_sub(p->shorted,p->load));
}
static inline int dt_h4_point_valid(const dt_solt_point *p){
  if(!dt_h4_sol_valid(p)||!dt_solt_cfinite(p->open_tx)||!dt_solt_cfinite(p->short_tx)||!dt_solt_cfinite(p->thru_rx)||!dt_solt_cfinite(p->thru_tx))return 0;
  dt_cpx slope=dt_div(dt_sub(p->short_tx,p->open_tx),dt_sub(p->shorted,p->open));
  dt_cpx ref=dt_sub(dt_sub(p->thru_tx,p->open_tx),dt_mul(slope,dt_sub(p->thru_rx,p->open)));
  if(!dt_h4_usable(ref))return 0;
  for(int er=0;er<2;er++){dt_cpx a=p->thru_rx,b=p->thru_tx;dt_solt_correct(p,1,er,&a,&b);
    if(!dt_solt_cfinite(a)||!dt_solt_cfinite(b)||fabsf(b.re-1)>=.001f||fabsf(b.im)>=.001f)return 0;}
  return 1;
}
/* Shared record assembly, used by both the firmware acquisition and simulator.
 * The caller clears this standard and all dependent flags before a sweep,
 * and commits its flag only after every frequency passes. */
static inline int dt_h4_capture_point(dt_h4_record a,unsigned type,unsigned k,dt_cpx rx,dt_cpx tx){
  if(type>H4_THRU_TX||k>=DT_H4_SOL_POINTS||!dt_solt_cfinite(rx)||(type!=H4_LOAD&&!dt_solt_cfinite(tx)))return 0;
  dt_h4_set(a,type,k,type==H4_THRU_TX?tx:rx);
  if(type==H4_OPEN)dt_h4_set(a,H4_OPEN_TX,k,tx);
  else if(type==H4_SHORT)dt_h4_set(a,H4_SHORT_TX,k,tx);
  else if(type==H4_THRU_TX)dt_h4_set(a,H4_THRU_RX,k,rx);
  if(type==H4_SHORT)return dt_h4_usable(dt_sub(rx,dt_h4_get(a,H4_OPEN,k)));
  if(type==H4_LOAD||type==H4_THRU_TX){dt_solt_point p=dt_h4_point(a,k,k,0);return type==H4_LOAD?dt_h4_sol_valid(&p):dt_h4_point_valid(&p);}
  return 1;
}
/* Raw observations are acquired on the rounded integer-Hz sweep grid.
 * Keep exact calibration knots exact, including those rounded down. */
static inline uint32_t dt_h4_grid(uint32_t lo,uint32_t hi,unsigned i){
  return lo+((uint64_t)(hi-lo)*i+(DT_H4_SOL_POINTS-1)/2)/(DT_H4_SOL_POINTS-1);
}
static inline unsigned dt_h4_grid_left(uint32_t lo,uint32_t hi,uint32_t f){
  if(f<=lo)return 0;
  if(f>=hi)return DT_H4_SOL_POINTS-1;
  unsigned i=(uint64_t)(f-lo)*(DT_H4_SOL_POINTS-1)/(hi-lo);
  while(i+1<DT_H4_SOL_POINTS&&dt_h4_grid(lo,hi,i+1)<=f)i++;
  return i;
}
typedef struct { unsigned i,j; float t; } dt_h4_interp;
/* Keep the old endpoint-clamping policy. Within range, never mix
 * measurements from different generator harmonic regimes. */
static inline int dt_h4_interp_at(uint32_t lo,uint32_t hi,uint32_t f,
                                   uint32_t (*harmonic)(uint32_t),dt_h4_interp *p){
  unsigned i=dt_h4_grid_left(lo,hi,f),j=i;
  float t=0;
  if(f>lo&&f<hi&&dt_h4_grid(lo,hi,i)!=f&&i+1<DT_H4_SOL_POINTS){
    j=i+1;unsigned h=harmonic(f);
    if(harmonic(dt_h4_grid(lo,hi,i))!=h){
      i=j;
      if(j+1<DT_H4_SOL_POINTS&&harmonic(dt_h4_grid(lo,hi,j+1))==h)j++;
    }else if(harmonic(dt_h4_grid(lo,hi,j))!=h){
      j=i;
      if(i>0&&harmonic(dt_h4_grid(lo,hi,i-1))==h)i--;
    }
    if(harmonic(dt_h4_grid(lo,hi,i))!=h||harmonic(dt_h4_grid(lo,hi,j))!=h)return 0;
    if(i!=j){uint32_t a=dt_h4_grid(lo,hi,i),b=dt_h4_grid(lo,hi,j);if(b>a)t=(float)((int64_t)f-a)/(b-a);}
  }
  *p=(dt_h4_interp){i,j,t};return 1;
}
#endif
