/* GPL-3.0-or-later. C port of calibration.hpp from NanoVNA-V2-DipStick-Improved
 * 7c1154190642ccfa62c63ff00ad4f375e1c7abf4.
 * Platform-neutral math only: no flash format or sweep acquisition assumptions.
 */
#ifndef DT_SOLT_MATH_H
#define DT_SOLT_MATH_H
#include <math.h>
#include <stdint.h>
#include <string.h>
typedef struct { float re, im; } dt_cpx;
typedef struct { dt_cpx open, shorted, load, open_tx, short_tx, thru_rx, thru_tx; } dt_solt_point;
static inline dt_cpx dt_c(float re,float im){return (dt_cpx){re,im};}
static inline dt_cpx dt_add(dt_cpx a,dt_cpx b){return dt_c(a.re+b.re,a.im+b.im);}
static inline dt_cpx dt_sub(dt_cpx a,dt_cpx b){return dt_c(a.re-b.re,a.im-b.im);}
static inline dt_cpx dt_scale(dt_cpx a,float k){return dt_c(a.re*k,a.im*k);}
static inline dt_cpx dt_mul(dt_cpx a,dt_cpx b){return dt_c(a.re*b.re-a.im*b.im,a.re*b.im+a.im*b.re);}
static inline float dt_norm(dt_cpx a){return a.re*a.re+a.im*a.im;}
static inline int dt_solt_finite(float x){uint32_t u;memcpy(&u,&x,sizeof u);return (u&0x7f800000u)!=0x7f800000u;}
static inline int dt_solt_cfinite(dt_cpx a){return dt_solt_finite(a.re)&&dt_solt_finite(a.im);}
static inline int dt_solt_nonzero(dt_cpx a){float p=dt_norm(a);return dt_solt_cfinite(a)&&dt_solt_finite(p)&&p>1e-30f;}
static inline dt_cpx dt_nan(void){return dt_c(NAN,NAN);}
static inline dt_cpx dt_div(dt_cpx a,dt_cpx b){
  if(!dt_solt_nonzero(b))return dt_nan();
  float p=dt_norm(b);
  return dt_c((a.re*b.re+a.im*b.im)/p,(a.im*b.re-a.re*b.im)/p);
}
/* Difference form: subtract directivity before multiplication. */
static inline dt_cpx dt_solt_reflection(const dt_solt_point *p,dt_cpx raw){
  dt_cpx u=dt_sub(p->open,p->load),v=dt_sub(p->load,p->shorted),delta=dt_sub(raw,p->load);
  if(!dt_solt_nonzero(dt_sub(p->shorted,p->open))||!dt_solt_nonzero(u)||!dt_solt_nonzero(v))return dt_nan();
  return dt_div(dt_mul(dt_add(u,v),delta),dt_add(dt_scale(dt_mul(u,v),2),dt_mul(dt_sub(u,v),delta)));
}
/* Forward T/R only. SOL-only S11 remains independent of S21 validity.
 * For SOL-only callers without measured leakage, use dt_solt_reflection alone.
 * The reference reflection is not assumed zero. */
static inline void dt_solt_correct(const dt_solt_point *p,int has_thru,int enhanced,dt_cpx *rx,dt_cpx *tx){
  const dt_cpx raw=*rx;
  const dt_cpx gamma=dt_solt_reflection(p,raw);
  *rx=gamma;
  if(!dt_solt_finite(gamma.re)||!dt_solt_finite(gamma.im)){*tx=dt_nan();return;}
  dt_cpx slope=dt_div(dt_sub(p->short_tx,p->open_tx),dt_sub(p->shorted,p->open));
  // Equivalent to intercept + slope*raw, in difference form to reduce cancellation.
  *tx=dt_sub(dt_sub(*tx,p->open_tx),dt_mul(slope,dt_sub(raw,p->open)));
  if(!has_thru)return;
  dt_cpx ref=dt_sub(dt_sub(p->thru_tx,p->open_tx),dt_mul(slope,dt_sub(p->thru_rx,p->open)));
  *tx=dt_div(*tx,ref);
  if(enhanced){
    dt_cpx es=dt_div(dt_sub(dt_sub(p->open,p->load),dt_sub(p->load,p->shorted)),dt_sub(p->open,p->shorted));
    dt_cpx gamma_ref=dt_solt_reflection(p,p->thru_rx);
    *tx=dt_mul(*tx,dt_div(dt_sub(dt_c(1,0),dt_mul(es,gamma)),dt_sub(dt_c(1,0),dt_mul(es,gamma_ref))));
  }
}
#endif
