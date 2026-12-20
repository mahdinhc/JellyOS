/* Theories > Einstein: 17 pictures, each drawn on demand (no picture cache). Shared helpers: th_lib.h. */
#include "th_lib.h"

static double gx(double u,double v){return 96+72*u+20*v;}
static double gy(double u,double v){return 26+14*v+20/(1+9*(u*u+v*v));}

static void p01(void){
 /* 01 E = mc2 */
 sky("01_emc2",25);gfx_text(&jy_fontL,8,6,"E = mc²",0);
 W(100,6,"1 g of mass");W(100,17,"= 9e13 J");W(100,28,"= 21 kt of TNT");
 disc(14,48,2,0);W(22,45,"1 g");gfx_tri(40,47,3,3,0);ball(78,46,11,3,-.5,.8);W(100,50,"mass = energy");
}

static void p02(void){
 /* 02 postulates */
 sky("02_postulates",20);W(3,2,"EINSTEIN 1905: TWO POSTULATES");
 gfx_rect(8,14,24,12,0);disc(14,28,2,0);disc(26,28,2,0);gfx_tri(36,18,3,3,0);ln(34,20,90,20,0);W(60,23,"c");W(6,31,"moving lamp");
 disc(18,48,3,0);ln(24,48,80,48,0);W(50,38,"c");W(6,54,"resting lamp");
 W(100,12,"1: same laws");W(100,22,"in all inertial");W(100,32,"frames");W(100,44,"2: light speed");W(100,54,"is always c");
}

static void p03(void){
 /* 03 length contraction */
 frame("03_length_contraction","LENGTH CONTRACTION","v = 0.8 c",0,0,0);
 gfx_rect(8,16,160,8,2);for(int i=1;i<10;i++)gfx_vline(8+i*16,16,23,2);S(8,27,"at rest: length L");
 gfx_rect(8,40,96,8,2);for(int i=1;i<10;i++)gfx_vline(8+(int)lround(i*9.6),40,47,2);S(8,51,"moving: 0.6 L");gfx_tri(110,41,3,3,2);
}

static void p04(void){
 /* 04 speed limit */
 frame("04_speed_limit","SPEED LIMIT","kinetic energy",0,0,0);
 gfx_hline(16,184,52,2);gfx_vline(18,12,52,2);dline(182,12,182,52,1);
 {double qx=18,qy=52,rx=18,ry=52;for(int p=18;p<=181;p++){double v=(p-18)/163.0*.98,g=1/sqrt(1-v*v),y=52-(g-1)/4.0*38,yn=52-(.5*v*v)/4.0*38;if(p>18){ln(qx,qy,p,y,2);ln(qx,qy+1,p,y+1,2);ln(rx,ry,p,yn,1);}qx=p;qy=y;rx=p;ry=yn;}}
 S(24,13,"relativistic");S(100,34,"Newton: mv²/2");SR(180,13,"c");
}

static void p05(void){
 /* 05 equivalence principle */
 sky("05_equivalence",15);W(3,2,"EQUIVALENCE PRINCIPLE");
 gfx_rect(10,14,60,32,0);gfx_tri(32,48,1,4,0);gfx_tri(42,48,1,4,0);disc(40,26,2,0);gfx_vline(40,29,35,1);gfx_tri(38,36,1,3,0);
 {double qx=10,qy=22;for(int i=0;i<=60;i++){double y=22+7.0*i*i/3600.0;if(i)ln(qx,qy,10+i,y,0);qx=10+i;qy=y;}}
 gfx_rect(114,14,60,32,0);gfx_fill(110,47,68,3,0);disc(144,26,2,0);gfx_vline(144,29,35,1);gfx_tri(142,36,1,3,0);
 {double qx=114,qy=22;for(int i=0;i<=60;i++){double y=22+7.0*i*i/3600.0;if(i)ln(qx,qy,114+i,y,0);qx=114+i;qy=y;}}
 Wm(88,26,"=");W(6,54,"accelerating rocket");W(112,54,"at rest on Earth");
}

static void p06(void){
 /* 06 curved spacetime */
 sky("06_curved_spacetime",10);W(3,2,"CURVED SPACETIME");
 for(int a=0;a<2;a++)for(int k=-8;k<=8;k++){double f=k/8.0,qx=0,qy=0;for(int i=0;i<=40;i++){double t=-1+2*i/40.0,u=a?f:t,v=a?t:f,x=gx(u,v),y=gy(u,v);if(i)ln(qx,qy,x,y,(v<-.35)?1:0);qx=x;qy=y;}}
 ball(96,40,6,3,-.4,.8);disc(lround(gx(.55,-.1)),lround(gy(.55,-.1))-3,2,0);disc(lround(gx(-.62,.1)),lround(gy(-.62,.1))-3,1,0);
 W(3,55,"mass bends space; orbits follow");
}

static void p07(void){
 /* 07 Einstein ring */
 sky("07_lensing",30);W(3,2,"EINSTEIN RING");
 for(int a=0;a<4;a++){double th=a*PI/2+.5;arc(96,34,24,24,th-.35,th+.35,0);arc(96,34,25,25,th-.3,th+.3,0);arc(96,34,23,23,th-.3,th+.3,0);}
 ell(96,34,24,24,1);ball(96,34,6,0,-.5,.8);W(3,55,"1919: starlight bent by the Sun");
}

static void p08(void){
 /* 08 Mercury */
 sky("08_mercury",15);
 double qx=0,qy=0;for(int rev=0;rev<3;rev++){for(int i=0;i<=120;i++){double th=(rev+i/120.0)*2*PI,r=20/(1+.55*cos(.93*th)),x=56+r*cos(th),y=34+r*sin(th);if(i||rev)ln(qx,qy,x,y,rev==2?0:1);qx=x;qy=y;}}
 ball(56,34,4,3,-.4,.8);
 W(108,10,"Mercury:");W(108,22,"orbit turns");W(108,34,"43 arcsec");W(108,46,"per century");W(108,56,"(exaggerated)");
}

static void p09(void){
 /* 09 gravitational waves */
 sky("09_gravity_waves",15);W(3,2,"GRAVITATIONAL WAVES");
 for(int r=0;r<3;r++){ell(40,34,16+r*8,13+r*7,1);}
 for(int arm=0;arm<2;arm++){double qx=0,qy=0;for(int i=0;i<=60;i++){double u=i/60.0,rr=18*pow(1-u,.6)+1,th=arm*PI+u*u*14,x=40+rr*cos(th),y=34+rr*.8*sin(th);if(i)ln(qx,qy,x,y,0);qx=x;qy=y;}}
 disc(lround(40+7*cos(9)),lround(34+7*.8*sin(9)),2,0);disc(lround(40-7*cos(9)),lround(34-7*.8*sin(9)),2,0);
 gfx_rect(96,14,92,38,1);gfx_hline(96,187,33,1);
 {double qx=0,qy=0;for(int i=0;i<=88;i++){double u=i/88.0,ph,am;if(u<.8){ph=6*u+60*pow(u,4);am=.12+.88*pow(u/.8,4);}else{ph=6*.8+60*pow(.8,4)+(u-.8)*40;am=exp(-(u-.8)*26);}
  double y=33-17*am*sin(ph);if(i)ln(qx,qy,96+i,y,0);qx=96+i;qy=y;}}
 W(98,55,"two holes merge");
}

static void p10(void){
 /* 10 Schwarzschild radius */
 sky("10_schwarzschild",20);
 ell(44,34,14,14,0);for(int y=-13;y<=13;y++)for(int x=-13;x<=13;x++)if(x*x+y*y<=169)lit(44+x,34+y,.12);

 for(int i=0;i<60;i++)if(i%2==0){double a=i*2*PI/60;px(lround(44+21*cos(a)),lround(34+21*sin(a)),1);}
 dline(44,34,58,34,0);W(46,24,"rs");
 W(92,4,"SCHWARZSCHILD");W(92,18,"rs = 2GM / c²");W(92,32,"Sun   2.95 km");W(92,46,"Earth  8.9 mm");
}

static void p11(void){
 /* 11 field equation */
 sky("11_field_equation",15);gfx_text(&jy_fontL,14,5,"G = 8πG T / c⁴",0);
 ball(34,40,7,3,-.5,.8);
 for(int j=0;j<3;j++){double qx=0,qy=0;for(int i=0;i<=30;i++){double x=130+i*1.6,y=30+j*8+4*sin(i*.25+j)-(i>8&&i<22?3:0);if(i)ln(qx,qy,x,y,0);qx=x;qy=y;}}
 arc(84,34,34,14,PI+.4,2*PI-.4,0);gfx_tri(115,30,3,3,0);arc(84,40,34,14,.4,PI-.4,0);gfx_tri(52,44,2,3,0);
 W(14,54,"matter");W(130,54,"spacetime");W(76,26,"curves");W(76,56,"moves");
}

static void p12(void){
 /* 12 photoelectric effect */
 frame("12_photoelectric","PHOTOELECTRIC EFFECT","1905",0,0,0);
 gfx_fill(6,36,44,4,2);for(int x=8;x<50;x+=4)gfx_vline(x,40,43,1);
 {double qx=10,qy=12;for(int i=0;i<=24;i++){double x=10+i*.55,y=12+i,xx=x+2*sin(i*1.3);if(i)ln(qx,qy,xx,y,2);qx=xx;qy=y;}}
 disc(30,30,1,2);ln(30,30,44,20,1);gfx_tri(42,18,3,3,2);disc(18,30,1,2);ln(18,30,10,20,1);W(0,0,"");S(4,46,"light quanta");S(4,54,"eject electrons");
 gfx_hline(84,184,52,2);gfx_vline(84,14,52,2);ln(110,52,180,16,2);ln(110,51,180,15,2);S(88,13,"KE = hf - W");S(100,54,"f0");SR(186,44,"f");S(88,23,"KE");
}

static void p13(void){
 /* 13 Brownian motion */
 sky("13_brownian",0);W(3,2,"BROWNIAN MOTION");
 {sd=77;double x=96,y=34,qx=x,qy=y;for(int i=0;i<260;i++){x+=rn(9)-4;y+=rn(9)-4;if(x<6)x=6;if(x>186)x=186;if(y<13)y=13;if(y>53)y=53;ln(qx,qy,x,y,i<230?1:0);qx=x;qy=y;}disc(lround(x),lround(y),3,0);
  for(int i=0;i<60;i++)px(6+rn(180),13+rn(41),1);}
 W(3,56,"jiggle = unseen molecules pushing");
}

static void p14(void){
 /* 14 Bose-Einstein condensate */
 frame("14_bec","BOSE-EINSTEIN CONDENSATE","ultracold",0,0,0);
 {const char*lb[3]={"warm","colder","condensate"};double h1[3]={10,12,10},s1[3]={15,12,10},h2[3]={0,6,30},s2[3]={1,3,2.5};
  for(int p=0;p<3;p++){int x0=6+p*62;gfx_hline(x0,x0+54,46,2);double qx=0,qy=0;for(int i=0;i<=54;i++){double x=i-27,y=46-h1[p]*exp(-x*x/(2*s1[p]*s1[p]))-h2[p]*exp(-x*x/(2*s2[p]*s2[p]));if(i)ln(qx,qy,x0+i,y,2);qx=x0+i;qy=y;}
   S(x0+27-TW(s_,lb[p])/2,50,lb[p]);}}
}

static void p15(void){
 /* 15 entanglement */
 sky("15_epr",20);W(3,2,"ENTANGLEMENT (EPR 1935)");
 disc(30,34,4,0);disc(162,34,4,0);dline(36,34,156,34,1);ell(96,34,5,5,0);disc(96,34,1,0);
 gfx_vline(30,16,28,0);gfx_tri(28,14,0,3,0);gfx_vline(162,40,52,0);gfx_tri(160,50,1,3,0);
 W(14,42,"A: up");W(140,18,"B: down");W(64,18,"always opposite");W(70,44,"linked source");
}

static void p16(void){
 /* 16 1905 papers */
 frame("16_annus","1905 PAPERS","miracle year",0,0,0);
 {const char*a[4]={"Light quanta","Atoms (Brownian)","Special relativity","E = mc²"},*b[4]={"Mar","May","Jun","Sep"};for(int i=0;i<4;i++){T(3,12+i*11,a[i]);TR(188,12+i*11,b[i]);}}
 gfx_invert(0,34,192,11);
}

static void p17(void){
 /* 17 relativity timeline */
 frame("17_timeline","RELATIVITY TIMELINE","1905 - 2019",0,0,0);
 {int yr[6]={1905,1915,1919,1971,2015,2019};const char*nm[6]={"SR","GR","eclipse","clocks","waves","M87"};char b[8];double ppy=172/120.0;
  gfx_fill(10,32,172,3,2);for(int y=1900;y<=2020;y+=10){int x=10+(int)lround((y-1900)*ppy);gfx_vline(x,29,31,2);gfx_vline(x,36,38,2);}
  for(int i=0;i<6;i++){int x=10+(int)lround((yr[i]-1900)*ppy);gfx_fill(x-1,28,3,9,2);sprintf(b,"%d",yr[i]);int up=(i==0||i==2||i==3||i==5);int tx=x-TW(s_,nm[i])/2,tx2=x-TW(s_,b)/2;
   if(i==0){tx=2;tx2=2;}if(i==2){tx=28;tx2=28;}if(i==5){tx=188-TW(s_,nm[i]);tx2=188-TW(s_,b);}
   int y=up?12:40;S(tx2,y,b);S(tx,y+9,nm[i]);}}
}

static void (*const PIC[])(void) = {p01,p02,p03,p04,p05,p06,p07,p08,p09,p10,p11,p12,p13,p14,p15,p16,p17};

void th_art_einstein(int i){ th_begin(i); PIC[i](); }
