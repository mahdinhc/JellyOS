/* Theories > Physics Laws: 12 pictures, each drawn on demand. Shared helpers: th_lib.h. */
#include "th_lib.h"

static void p01(void){
 frame("01_inertia","NEWTON'S 1ST LAW","inertia",0,0,0);
 gfx_hline(6,186,44,2);for(int i=0;i<5;i++){disc(20+i*28,40,3,2);if(i)dline(20+(i-1)*28+4,40,20+i*28-4,40,1);}
 arrow(130,26,170,26,2);S(10,12,"no net force:");S(10,21,"same speed,");S(10,30,"same direction");S(2,57,"a body keeps moving unless pushed");
}
static void p02(void){
 frame("02_f_ma","NEWTON'S 2ND LAW","F = m a",0,0,0);
 gfx_hline(6,100,46,2);gfx_rect(20,32,22,14,2);arrow(44,39,76,39,2);S(46,30,"F");arrow(18,39,6,39,1);
 gfx_hline(120,184,52,2);gfx_vline(120,12,52,2);ln(120,52,180,16,2);S(124,12,"a");SR(184,55,"F");S(2,57,"double the force, double a");
}
static void p03(void){
 frame("03_action_reaction","NEWTON'S 3RD LAW","pairs",0,0,0);
 ell(70,22,5,5,2);ln(70,27,70,40,2);ln(70,32,62,38,2);ln(70,32,78,36,2);ln(70,40,64,50,2);ln(70,40,76,50,2);
 ell(120,22,5,5,2);ln(120,27,120,40,2);ln(120,32,112,36,2);ln(120,32,128,38,2);ln(120,40,114,50,2);ln(120,40,126,50,2);
 arrow(66,34,40,34,2);arrow(124,34,150,34,2);S(44,24,"F");S(144,24,"F");S(2,57,"equal size, opposite direction");
}
static void p04(void){
 frame("04_gravitation","GRAVITATION","Newton 1687",0,0,0);
 disc(30,26,8,2);disc(100,26,4,2);ln(38,26,96,26,1);S(52,18,"r");S(8,40,"F = G m1 m2 / r²");
 gfx_hline(116,186,52,2);gfx_vline(116,12,52,2);{double qx=0,qy=0;for(int x=120;x<=186;x++){double r=(x-116)/16.0,y=52-38/(r*r);if(y<12)y=12;if(x>120)ln(qx,qy,x,y,2);qx=x;qy=y;}}
 S(120,12,"F");S(2,57,"twice as far: a quarter the pull");
}
static void p05(void){
 frame("05_kepler","KEPLER'S LAWS","planets",0,0,0);
 double a=50,b=22,f=sqrt(a*a-b*b);int cx=70,cy=34;ell(cx,cy,a,b,2);disc((int)(cx+f),cy,3,2);
 disc((int)(cx-a),cy,1,2);
 for(int k=0;k<2;k++){double t0=k?2.0:-.35,t1=t0+.55;int n=10;for(int i=0;i<=n;i++){double t=t0+(t1-t0)*i/n;ln(cx+f,cy,cx+a*cos(t),cy+b*sin(t),1);}}
 S(118,12,"1 ellipse");S(118,22,"2 equal areas,");S(118,30,"  equal times");S(118,40,"3 T² ~ a³");S(2,57,"faster when closer to the Sun");
}
static void p06(void){
 frame("06_projectile","PROJECTILE","gravity + inertia",0,0,0);
 gfx_hline(6,186,52,2);double qx=10,qy=52;for(int i=1;i<=60;i++){double t=i/60.0,x=10+t*170,y=52-(4*t*(1-t))*38;ln(qx,qy,x,y,2);if(i%6==0)disc((int)x,(int)y,1,2);qx=x;qy=y;}
 arrow(70,46,110,46,1);S(112,43,"vx stays");arrow(10,52,22,36,2);S(2,57,"sideways speed constant, falls at g");
}
static void p07(void){
 frame("07_energy","ENERGY CONSERVED","pendulum",0,0,0);
 gfx_hline(40,80,10,2);for(int k=0;k<3;k++){double a=k==0?-.9:k==1?0:.9;double x=60+38*sin(a),y=10+38*cos(a);ln(60,10,x,y,k==1?2:1);disc((int)x,(int)y,3,2);}
 S(112,11,"PE");S(128,11,"KE");S(144,11,"sum");
 int xs[3]={110,126,146},fh[3]={18,12,30};for(int i=0;i<3;i++){gfx_rect(xs[i],20,10,32,2);gfx_fill(xs[i],52-fh[i],10,fh[i],2);}
 S(2,57,"PE + KE stays the same (no friction)");
}
static void p08(void){
 frame("08_thermo","THERMODYNAMICS","heat engine",0,0,0);
 gfx_rect(100,10,64,11,2);S(110,12,"HOT  Th");gfx_rect(100,26,64,12,2);S(116,29,"engine");gfx_rect(100,43,64,11,2);S(108,45,"COLD  Tc");
 arrow(132,21,132,26,2);arrow(132,38,132,43,2);arrow(164,32,186,32,2);S(168,22,"W");
 S(4,14,"1 energy is kept");S(4,26,"2 entropy rises");S(4,38,"3 no T = 0 K");S(2,57,"best efficiency: 1 - Tc/Th");
}
static void p09(void){
 frame("09_gas","IDEAL GAS","P V = n R T",0,0,0);
 gfx_rect(16,14,60,36,2);gfx_hline(16,76,30,2);gfx_fill(14,28,64,3,2);gfx_vline(46,18,28,2);
 for(int i=0;i<14;i++){disc(20+rn(54),34+rn(12),1,2);}
 gfx_hline(110,186,52,2);gfx_vline(110,12,52,2);{double qx=0,qy=0;for(int x=116;x<=186;x++){double v=(x-110)/18.0,y=52-40/(v+.3)*0.9;if(y<12)y=12;if(x>116)ln(qx,qy,x,y,2);qx=x;qy=y;}}
 S(114,12,"P");SR(186,55,"V");S(2,57,"squeeze it: pressure goes up");
}
static void p10(void){
 frame("10_em_wave","LIGHT IS A WAVE","Maxwell 1865",0,0,0);
 gfx_hline(6,186,34,1);double qx=0,qy=0,rx=0,ry=0;for(int x=8;x<=180;x++){double y=34-16*sin(x*.12),z=34-7*sin(x*.12);if(x>8){ln(qx,qy,x,y,2);ln(rx,ry,x+z*0,z,1);}qx=x;qy=y;rx=x;ry=z;}
 S(8,10,"E");S(20,10,"B at 90°");S(120,10,"c = 1/√(μ0 ε0)");arrow(100,54,170,54,2);S(2,57,"speed");
}
static void p11(void){
 frame("11_induction","INDUCTION","Faraday 1831",0,0,0);
 for(int i=0;i<5;i++)ell(128+i*6,38,7,10,2);gfx_rect(14,32,26,12,2);S(19,35,"N S");arrow(44,38,84,38,2);
 ln(128,48,128,54,2);ln(152,48,152,54,2);gfx_hline(128,152,54,2);S(14,12,"move the magnet:");S(14,21,"EMF = -dΦ/dt");S(2,57,"a changing field makes a current");
}
static void p12(void){
 frame("12_refraction","REFRACTION","Snell's law",0,0,0);
 gfx_fill(0,34,192,22,1);gfx_hline(0,191,34,2);dline(96,10,96,54,1);ln(46,12,96,34,2);ln(96,34,126,54,2);
 S(30,11,"n1 sin a = n2 sin b");S(6,44,"slower: bends in");S(2,57,"light bends going into water");
}
static void (*const PIC[])(void)={p01,p02,p03,p04,p05,p06,p07,p08,p09,p10,p11,p12};
void th_art_physics(int i){th_begin(i);PIC[i]();}
