/* Theories > Time Travel: 16 pictures, each drawn on demand (no picture cache). Shared helpers: th_lib.h. */
#include "th_lib.h"

static void darc(double cx,double cy,double rx,double ry,double a0,double a1,int c){int n=(int)(fabs(a1-a0)*(rx>ry?rx:ry)*1.2)+8;for(int i=0;i<=n;i++)if((i/2)%2==0){double a=a0+(a1-a0)*i/n;px(lround(cx+rx*cos(a)),lround(cy+ry*sin(a)),c);}}
/* light cone: apex x,y, axis tilted toward (tx,ty) by k (0 upright, 1 sideways) */
static void cone2(double x,double y,double tx,double ty,double k,double L,int c){
 double ax=tx*k,ay=-(1-k)+ty*k*0,al=hypot(ax,ay);ax/=al;ay/=al;
 for(int s=-1;s<=1;s+=2){double a=s*.55,ex=ax*cos(a)-ay*sin(a),ey=ax*sin(a)+ay*cos(a);ln(x,y,x+L*ex,y+L*ey,c);}}

static void p01(void){
 /* 01 two directions */
 sky("01_two_directions",20);W(3,2,"TWO DIRECTIONS OF TRAVEL");
 gfx_hline(8,182,34,0);gfx_tri(180,31,3,3,0);for(int x=14;x<180;x+=16)gfx_vline(x,32,36,1);
 W(4,38,"past");W(150,38,"future");disc(70,34,3,0);W(62,40,"you");
 arc(105,34,35,16,PI,2*PI,0);gfx_tri(138,31,1,3,0);W(86,10,"forward: allowed");
 darc(45,34,25,14,0,PI,0);gfx_tri(18,36,2,3,0);W(8,54,"backward: no evidence");
}

static void p02(void){
 /* 02 fast ship */
 frame("02_fast_ship","FAST SHIP","1 ship year =","v-","","v+");
 {double v[3]={.9,.99,.9999};const char*vl[3]={"v = 0.9 c","v = 0.99 c","v = 0.9999 c"};char b[24];
  for(int i=0;i<3;i++){double g=1/sqrt(1-v[i]*v[i]);if(g<10)sprintf(b,"%.1f y outside",g);else sprintf(b,"%.0f y outside",g);kv(i,vl[i],b);}sel(2);}
}

static void p03(void){
 /* 03 Krikalev */
 card("03_krikalev","SPACE RECORD","Krikalev: 803 days","in orbit: ~0.02 s","into the future");
 ball(28,66,30,0,-.6,.8);arc(28,66,38,38,PI+.3,2*PI-.1,1);
 {double a=-1.0,sx=28+38*cos(a),sy=66+38*sin(a);gfx_fill(lround(sx)-3,lround(sy)-2,6,5,0);gfx_fill(lround(sx)-12,lround(sy)-1,8,3,0);gfx_fill(lround(sx)+5,lround(sy)-1,8,3,0);
  clk(lround(sx)+22,lround(sy)+4,7,10,10,0);dline(sx+4,sy+2,sx+16,sy+4,1);}
}

static void p04(void){
 /* 04 Godel universe */
 card("04_godel","GODEL UNIVERSE","rotating, 1949","tilted light cones","closed time loops");
 {double cx=44,cy=34;for(int k=0;k<3;k++){double r=12+k*12;ell(cx,cy,r,r*.9,1);}
  for(int k=0;k<3;k++){double r=12+k*12,kk=.25+k*.3;for(int i=0;i<4;i++){double th=i*PI/2+.5+k*.4,Px=cx+r*cos(th),Py=cy+r*.9*sin(th),tx=-sin(th),ty=cos(th)*.9;
    cone2(Px,Py,tx,ty,kk,7,0);disc(lround(Px),lround(Py),1,0);}}
  disc(lround(cx),lround(cy),2,0);arc(cx,cy,5,5,.3,4.2,0);gfx_tri(cx+3,cy-8,3,2,0);}
}

static void p05(void){
 /* 05 Tipler cylinder */
 card("05_tipler","TIPLER CYLINDER","spinning, dense","infinitely long","(1974 solution)");
 {double cx=44;gfx_vline(28,12,56,1);gfx_vline(60,12,56,1);ell(cx,12,16,4,0);arc(cx,56,16,4,0,PI,0);arc(cx,56,16,4,PI,2*PI,1);
  for(int h=0;h<3;h++){double ph=h*2*PI/3,qx=0,qy=0;for(int i=0;i<=60;i++){double u=i/60.0,a=ph+u*14,y=56-44*u,x=cx+16*cos(a),ys=y+4*sin(a);if(i)ln(qx,qy,x,ys,sin(a)>0?0:1);qx=x;qy=ys;}}
  arc(cx,6,22,5,.4,PI-.4,0);gfx_tri(cx-24,5,1,3,0);}
}

static void p06(void){
 /* 06 cosmic strings */
 sky("06_cosmic_strings",25);W(3,2,"TWO COSMIC STRINGS PASSING");
 gfx_vline(60,12,50,0);gfx_vline(61,12,50,0);gfx_vline(132,12,50,0);gfx_vline(133,12,50,0);
 gfx_tri(58,8,0,3,0);gfx_tri(130,50,1,3,0);W(40,54,"near c");W(112,54,"near c");
 {double qx=0,qy=0;for(int i=0;i<=80;i++){double t=2*PI*i/80,x=96+62*cos(t),y=34+16*sin(t);if(i)ln(qx,qy,x,y,i%7<5?0:1);qx=x;qy=y;}}
 gfx_tri(94,16,3,3,0);W(76,31,"loop path");
}

static void p07(void){
 /* 07 wormhole time machine */
 card("07_wormhole_machine","WORMHOLE LOOP","fast end ages less","exit before entry","needs exotic matter");
 gfx_vline(12,8,58,0);gfx_vline(13,8,58,0);ln(50,58,74,34,0);ln(74,34,50,8,0);
 dline(12,58,50,58,1);dline(50,8,12,22,0);gfx_tri(12,19,2,3,0);
 gfx_vline(5,8,22,1);gfx_hline(3,7,8,1);gfx_hline(3,7,22,1);W(14,30,"A");W(60,50,"B");W(18,10,"Δt");
}

static void p08(void){
 /* 08 warp bubble */
 sky("08_warp_bubble",0);W(3,2,"WARP BUBBLE");
 for(int i=0;i<16;i++){double x0=8+i*12,qx=0,qy=0;for(int j=0;j<=44;j++){double y=12+j,r2=(x0-96)*(x0-96)+(y-34)*(y-34),G=exp(-r2/700.0),d=(x0>96?-1:1)*9*G*fabs(x0-96)/30.0*(x0>96?1:-1)*-1,x=x0+d;if(j)ln(qx,qy,x,y,1);qx=x;qy=y;}}
 for(int j=0;j<8;j++){double y0=12+j*6.3,qx=0,qy=0;for(int i=0;i<=180;i++){double x=6+i,r2=(x-96)*(x-96)+(y0-34)*(y0-34),G=exp(-r2/500.0),y=y0+(y0>34?1:-1)*5*G;if(i)ln(qx,qy,x,y,1);qx=x;qy=y;}}
 ell(96,34,13,13,0);disc(96,34,2,0);gfx_tri(110,31,3,3,0);W(6,54,"expands");W(143,54,"contracts");
}

static void p09(void){
 /* 09 spinning black hole */
 card("09_kerr","SPINNING HOLE","Kerr: ring core","loops inside the","inner horizon?");
 {double cx=44,cy=34;rell(cx,cy,30,22,0,1);ell(cx,cy,20,20,0);ell(cx,cy,12,12,1);ell(cx,cy,9,3,0);ell(cx,cy+1,9,3,0);
  arc(cx,cy-24,18,5,PI+.5,2*PI-.5,0);gfx_tri(cx+14,cy-27,3,3,0);}
}

static void p10(void){
 /* 10 negative energy */
 card("10_casimir","NEGATIVE ENERGY","Casimir plates","pull together","tiny, measured");
 gfx_fill(32,12,3,44,0);gfx_fill(58,12,3,44,0);
 for(int y=16;y<=52;y+=12){double qx=35,qy=y;for(int i=0;i<=22;i++){double x=35+i,yy=y+3*sin(i/22.0*PI*2);if(i)ln(qx,qy,x,yy,1);qx=x;qy=yy;}}
 for(int y=16;y<=52;y+=12){double qx=0,qy=0;for(int i=0;i<=26;i++){double x=6+i,yy=y+3*sin(i*.9);if(i)ln(qx,qy,x,yy,1);qx=x;qy=yy;}}
 gfx_tri(20,32,3,3,0);gfx_tri(66,32,2,3,0);
}

static void p11(void){
 /* 11 chronology protection */
 card("11_chronology","CHRONOLOGY","Hawking 1992:","physics may forbid","time loops");
 ell(10,34,4,11,0);ell(64,34,4,11,0);
 {double qx=14,qy=34;for(int i=0;i<=44;i++){double x=14+i,a=1+i*.27,y=34-a*sin(i*.7);if(i)ln(qx,qy,x,y,0);qx=x;qy=y;}}
 ln(60,34,64,24,0);ln(60,34,66,40,0);ln(60,34,56,22,0);ln(60,34,52,44,0);W(14,52,"feedback grows");
}

static void p12(void){
 /* 12 grandfather paradox */
 sky("12_grandfather",20);W(3,2,"GRANDFATHER PARADOX");
 gfx_hline(8,184,34,0);gfx_tri(182,31,3,3,0);disc(40,34,3,0);disc(100,34,3,0);disc(170,34,3,0);
 W(24,40,"grandfather");W(86,40,"you born");W(156,40,"you");
 ln(94,28,106,40,0);ln(94,40,106,28,0);ln(95,28,107,40,0);ln(95,40,107,28,0);
 darc(105,34,65,20,PI,2*PI,0);gfx_tri(36,38,0,3,0);W(76,19,"go back, stop it");W(80,53,"then you never go back");
}

static void p13(void){
 /* 13 billiard ball loop */
 sky("13_billiard",18);W(3,2,"BILLIARD BALL LOOP");
 gfx_rect(4,12,114,42,1);ell(104,44,3,7,0);ell(22,20,3,7,0);W(98,30,"A");W(14,30,"B");
 ln(8,48,60,32,0);dline(60,32,102,44,0);ln(24,20,60,32,0);dline(60,32,112,16,1);
 ln(55,27,65,37,0);ln(55,37,65,27,0);ln(60,25,60,39,0);ln(53,32,67,32,0);
 W(122,18,"ball hits its");W(122,28,"own past self");W(122,38,"so it enters");W(122,48,"the mouth");
}

static void p14(void){
 /* 14 bootstrap loop */
 card("14_bootstrap","BOOTSTRAP LOOP","a book is sent back","and copied from","itself: no author");
 ell(44,34,22,22,1);
 for(int i=0;i<4;i++){double th=i*PI/2+.4,x=44+22*cos(th),y=34+22*sin(th);disc(lround(x),lround(y),1,0);}
 arc(44,34,22,22,-1.2,-.3,0);gfx_tri(63,23,3,3,0);arc(44,34,22,22,.4,1.3,0);gfx_tri(36,56,2,3,0);arc(44,34,22,22,2.0,2.9,0);arc(44,34,22,22,3.6,4.5,0);
 gfx_fill(36,26,16,16,0);gfx_fill(38,28,12,12,2);gfx_hline(40,48,31,0);gfx_hline(40,48,34,0);gfx_hline(40,48,37,0);
}

static void p15(void){
 /* 15 parallel timelines */
 sky("15_deutsch",15);W(3,2,"PARALLEL TIMELINES");
 gfx_hline(8,184,22,0);gfx_hline(8,184,46,0);gfx_tri(182,19,3,3,0);gfx_tri(182,43,3,3,0);
 W(8,12,"timeline A: unchanged");W(8,50,"timeline B: new branch");
 disc(140,22,3,0);dline(140,22,60,46,0);gfx_tri(57,44,2,3,0);disc(60,46,3,0);W(86,28,"jump back");
}

static void p16(void){
 /* 16 verdict */
 frame("16_verdict","VERDICT","today","BACK","","NEXT");
 kv(0,"Forward trip","real, tiny");kv(1,"Backward trip","not seen");kv(2,"It would need","exotic matter");sel(1);
}

static void (*const PIC[])(void) = {p01,p02,p03,p04,p05,p06,p07,p08,p09,p10,p11,p12,p13,p14,p15,p16};

void th_art_travel(int i){ th_begin(i); PIC[i](); }
