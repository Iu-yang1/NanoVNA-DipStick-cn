/* C host regression derived from SAA-2N tests/test_solt.cpp (GPL-3.0-or-later). */
#include <assert.h>
#include <complex.h>
#include <stdio.h>
#include "../vna_modules/dt_solt_math.h"
static float complex d,er,es,leak,slope,tracking;
static dt_cpx cv(float complex x){return dt_c(crealf(x),cimagf(x));}
static float complex reflect(float complex g){return d+er*g/(1.f-es*g);}
static float complex transmit(float complex g,float complex t){return tracking*t/(1.f-es*g)+leak+slope*reflect(g);}
static void near(dt_cpx a,float complex b){assert(cabsf((a.re+I*a.im)-b)<2e-5f);}
int main(void){
  es=.24f-.19f*I;leak=.018f+.006f*I;slope=.03f-.015f*I;
  tracking=powf(10.f,-2.5f/20.f)*cexpf(.7f*I);
  const float complex gref=.08f-.04f*I;
  for(int j=0;j<3;j++){
    const float directivities[]={.04f,.25f,.7f};
    d=directivities[j]-.02f*I;er=j==0?.82f+.15f*I:.15f+.07f*I;
    dt_solt_point p={cv(reflect(1)),cv(reflect(-1)),cv(reflect(0)),cv(transmit(1,0)),cv(transmit(-1,0)),cv(reflect(gref)),cv(transmit(gref,1))};
    for(int enhanced=0;enhanced<2;enhanced++){
      dt_cpx a=p.thru_rx,b=p.thru_tx;
      dt_solt_correct(&p,1,enhanced,&a,&b);near(a,gref);near(b,1);
      for(int k=0;k<41;k++){
        float complex g=.65f*cexpf(I*k*.151f),t=.1f*cexpf(I*k*.07f);
        a=cv(reflect(g));b=cv(transmit(g,t));
        dt_solt_correct(&p,1,enhanced,&a,&b);near(a,g);
        near(b,enhanced?t:t*(1.f-es*gref)/(1.f-es*g));
      }
      const float complex gs[]={0,.0001f+.0002f*I,gref,.8f-.3f*I,1,-1};
      for(unsigned k=0;k<sizeof gs/sizeof gs[0];k++)near(dt_solt_reflection(&p,cv(reflect(gs[k]))),gs[k]);
    }
    dt_cpx a=cv(reflect(.35f-.2f*I)),b=dt_nan();
    p.open_tx=dt_nan();
    dt_solt_correct(&p,0,0,&a,&b);near(a,.35f-.2f*I);
    assert(!dt_solt_finite(b.re));
    p.shorted=p.open;assert(!dt_solt_finite(dt_solt_reflection(&p,a).re));
    assert(!dt_solt_nonzero(dt_c(3e38f,3e38f)));
  }
  /* Independent complex-double forward model: multiple source match angles,
   * high directivity, varying tracking and non-zero THRU mismatch. */
  for(int k=0;k<1000;k++){
    double complex ed=(.02+.68*(k%17)/16.)*cexp(I*.17*k);
    double complex e=.3*cexp(I*.11*k),r=(.1+.8*(k%23)/22.)*cexp(I*.13*k);
    double complex l=.04*cexp(I*.19*k),ls=.03*cexp(I*.29*k),tr=.7*cexp(I*.31*k);
    double complex gr=.15*cexp(I*.23*k),g=.8*cexp(I*.41*k),t=(.001+.4*(k%29)/28.)*cexp(I*.37*k);
    double complex ro=ed+r/(1.-e),rs=ed-r/(1.+e),rr=ed+r*gr/(1.-e*gr),rd=ed+r*g/(1.-e*g);
    dt_solt_point p={cv(ro),cv(rs),cv(ed),cv(l+ls*ro),cv(l+ls*rs),cv(rr),cv(l+ls*rr+tr/(1.-e*gr))};
    for(int er=0;er<2;er++){dt_cpx a=cv(rd),b=cv(l+ls*rd+tr*t/(1.-e*g));dt_solt_correct(&p,1,er,&a,&b);near(a,g);near(b,er?t:t*(1.-e*gr)/(1.-e*g));}
  }
  puts("H4 SOLT: 1000 independent complex-double cases, leakage, mismatch, THRU unity and ER modes passed");
}
