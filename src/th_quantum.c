/* Theories > Quantum: 11 pictures, each drawn on demand. Shared helpers: th_lib.h. */
#include "th_lib.h"

static void cat(int cx,int cy,int dead){   /* a small cat face */
 ell(cx,cy,7,6,2);ln(cx-6,cy-3,cx-5,cy-9,2);ln(cx-5,cy-9,cx-2,cy-5,2);ln(cx+6,cy-3,cx+5,cy-9,2);ln(cx+5,cy-9,cx+2,cy-5,2);
 if(dead){ln(cx-4,cy-2,cx-2,cy,2);ln(cx-2,cy-2,cx-4,cy,2);ln(cx+2,cy-2,cx+4,cy,2);ln(cx+4,cy-2,cx+2,cy,2);}else{disc(cx-3,cy-1,1,2);disc(cx+3,cy-1,1,2);}
 px(cx,cy+2,2);ln(cx-2,cy+3,cx+2,cy+3,2);
}
static void p01(void){
 frame("01_double_slit","DOUBLE SLIT","waves or particles?",0,0,0);
 disc(6,32,2,2);dline(9,32,62,32,2);gfx_fill(63,10,3,16,2);gfx_fill(63,29,3,7,2);gfx_fill(63,39,3,16,2);
 for(int r=10;r<=40;r+=10){arc(66,27,r,r,-1.1,1.1,1);arc(66,37,r,r,-1.1,1.1,1);}
 gfx_vline(150,10,54,2);
 for(int y=10;y<=54;y++){double d=y-32,q=pow(cos(d*.45),2)*exp(-pow(d/16,2));gfx_hline(152,152+(int)(q*32),y,2);}
 S(2,57,"single electrons still build fringes");
}
static void wave(double c,double w,double k,double base,double amp,double x0,double x1){
 double qx=0,qy=0;for(int x=(int)x0;x<=(int)x1;x++){double e=exp(-pow((x-c)/w,2)),y=base-amp*e*cos(k*(x-c));if(x>(int)x0)ln(qx,qy,x,y,2);qx=x;qy=y;}}
static void bump(double c,double w,double base,double amp,double x0,double x1){
 double qx=0,qy=0;for(int x=(int)x0;x<=(int)x1;x++){double y=base-amp*exp(-pow((x-c)/w,2));if(x>(int)x0)ln(qx,qy,x,y,2);qx=x;qy=y;}}
static void p02(void){
 frame("02_uncertainty","UNCERTAINTY","Heisenberg 1927",0,0,0);
 S(30,11,"position");S(122,11,"momentum");
 wave(50,9,1.0,26,8,6,94);bump(140,26,34,14,100,186);gfx_hline(100,186,34,1);
 wave(50,30,1.0,46,8,6,94);bump(140,7,54,14,100,186);gfx_hline(100,186,54,1);
 gfx_hline(0,191,36,1);gfx_hline(0,191,36,1);
 S(2,57,"narrow in one = wide in the other");
}
static void p03(void){
 frame("03_superposition","SUPERPOSITION","Schrodinger 1935",0,0,0);
 gfx_rect(70,16,52,36,2);T(91,26,"?");disc(79,45,2,2);gfx_hline(76,82,40,1);
 cat(32,34,0);S(14,44,"alive");cat(160,34,1);S(144,44,"dead");
 ln(62,34,52,34,2);ln(130,34,140,34,2);S(2,57,"unopened: both, until measured");
}
static void p04(void){
 frame("04_tunnelling","TUNNELLING","through a barrier",0,0,0);
 gfx_fill(80,14,32,38,1);gfx_rect(80,14,32,38,2);gfx_hline(4,186,33,1);
 double qx=0,qy=0;for(int x=4;x<=186;x++){double a=x<80?11:x<112?11*exp(-(x-80)/9.0):2.6,y=33-a*sin(x*.55);if(x>4)ln(qx,qy,x,y,2);qx=x;qy=y;}
 S(10,12,"particle wave");S(118,12,"smaller wave");S(2,57,"it leaks through; no climbing needed");
}
static void p05(void){
 frame("05_bohr","BOHR ATOM","hydrogen",0,0,0);
 int cx=40,cy=34;disc(cx,cy,3,2);ell(cx,cy,9,9,1);ell(cx,cy,17,17,1);ell(cx,cy,25,25,1);
 disc(cx+17,cy,2,2);disc(cx-18,cy+17,1,2);
 for(int i=0;i<12;i++){double t=i*.7;px(lround(cx+20+i*2+0),lround(cy-14-i*0+2*sin(t*3)),2);}
 S(76,12,"E(n) = -13.6 / n² eV");S(76,24,"n=1: -13.6 eV");S(76,34,"n=2:  -3.4 eV");S(76,44,"n=3:  -1.5 eV");S(76,55,"3 to 2: red, 656 nm");
}
static void p06(void){
 frame("06_box","PARTICLE IN A BOX","energy levels",0,0,0);
 gfx_vline(24,10,54,2);gfx_vline(110,10,54,2);
 for(int n=1;n<=3;n++){double base=52-n*n*4.2;gfx_hline(24,110,(int)base,1);double qx=0,qy=0;for(int x=24;x<=110;x++){double y=base-5*sin(n*PI*(x-24)/86.0);if(x>24)ln(qx,qy,x,y,2);qx=x;qy=y;}char b[8];sprintf(b,"n=%d",n);S(118,(int)base-3,b);}
 S(146,12,"E ~ n²");S(2,57,"smaller box = higher energy");
}
static void p07(void){
 frame("07_spin","SPIN","Stern-Gerlach 1922",0,0,0);
 disc(6,32,2,2);ln(8,32,66,32,2);gfx_fill(68,12,26,12,2);gfx_fill(68,40,26,12,2);W(78,14,"N");W(78,43,"S");
 ln(94,32,120,32,2);ln(120,32,170,18,2);ln(120,32,170,46,2);gfx_vline(172,10,54,2);disc(172,18,2,2);disc(172,46,2,2);
 S(150,12,"up");S(144,47,"down");S(2,57,"only two spots, not a smear");
}
static void p08(void){
 frame("08_pauli","PAULI EXCLUSION","oxygen: 1s 2s 2p",0,0,0);
 const char*nm[3]={"1s","2s","2p"};int nb[3]={1,1,3};int up[5]={1,1,1,1,1},dn[5]={1,1,1,0,0};
 int idx=0;for(int r=0;r<3;r++){int y=40-r*14;S(4,y+3,nm[r]);for(int b=0;b<nb[r];b++){int x=28+b*18;gfx_rect(x,y,16,12,2);int u=up[idx],d=dn[idx];idx++;
  if(u){ln(x+5,y+9,x+5,y+3,2);ln(x+5,y+3,x+3,y+5,2);ln(x+5,y+3,x+7,y+5,2);}
  if(d){ln(x+11,y+3,x+11,y+9,2);ln(x+11,y+9,x+9,y+7,2);ln(x+11,y+9,x+13,y+7,2);}}}
 S(90,14,"no two electrons");S(90,24,"share all four");S(90,34,"quantum numbers");S(90,46,"so shells fill up");
}
static double planck(double l,double T){return 1/(pow(l,5)*(exp(14388.0/(l*T))-1));}
static void p09(void){
 frame("09_blackbody","BLACKBODY","Planck 1900",0,0,0);
 gfx_hline(14,186,52,2);gfx_vline(14,10,52,2);double mx=planck(.48,6000);double Ts[3]={6000,5000,4000};
 for(int k=0;k<3;k++){double qx=0,qy=0;for(int x=15;x<=186;x++){double l=.2+(x-15)/171.0*2.6,y=52-planck(l,Ts[k])/mx*38;if(y<10)y=10;if(x>15)ln(qx,qy,x,y,k==0?2:1);qx=x;qy=y;}}
 {double qx=0,qy=0;for(int x=40;x<=186;x++){double l=.2+(x-15)/171.0*2.6,y=52-(5000/(14388.0*pow(l,4)))/mx*38;if(y<10)y=10;if(x>40&&(x&3)<2)ln(qx,qy,x,y,2);qx=x;qy=y;}}
 S(100,11,"dark: 6000 K");S(100,19,"light: 4000 K");S(100,27,"dashed: classical");SR(186,55,"wavelength");
}
static void p10(void){
 frame("10_bloch","QUBIT","Bloch sphere",0,0,0);
 int cx=56,cy=34;ell(cx,cy,22,22,2);arc(cx,cy,22,7,0,PI,1);arc(cx,cy,22,7,PI,2*PI,2);gfx_vline(cx,8,60,1);ln(cx-26,cy+10,cx+26,cy-10,1);
 S(cx-3,8,"0");S(cx-3,54,"1");double ax=cx+14,ay=cy-12;ln(cx,cy,ax,ay,2);disc((int)ax,(int)ay,2,2);
 S(90,12,"bit: 0 or 1");S(90,24,"qubit: any point");S(90,34,"on the sphere");S(90,46,"measure: 0 or 1 only");
}
static void p11(void){
 frame("11_orbitals","ORBITALS","hydrogen",0,0,0);
 for(int i=0;i<350;i++){double r=-log((rn(1000)+1)/1001.0)*5.0,t=rn(628)/100.0;px(lround(30+r*cos(t)),lround(34+r*sin(t)),2);}
 for(int i=0;i<250;i++){double r=-log((rn(1000)+1)/1001.0)*3.5,t=rn(628)/100.0;double s=rn(2)?1:-1;px(lround(96+r*cos(t)*.6),lround(34+s*(9+r*sin(t)*.9)),2);}
 for(int i=0;i<300;i++){double r=-log((rn(1000)+1)/1001.0)*3.2,t=rn(628)/100.0;int l=rn(4);double a=l*PI/2+PI/4;px(lround(162+(10*cos(a)+r*cos(t)*.6)),lround(34+(10*sin(a)+r*sin(t)*.6)),2);}
 S(20,56,"1s");S(88,56,"2p");S(154,56,"3d");
}
static void (*const PIC[])(void)={p01,p02,p03,p04,p05,p06,p07,p08,p09,p10,p11};
void th_art_quantum(int i){th_begin(i);PIC[i]();}
