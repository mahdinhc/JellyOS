/* Theories > Cosmology: 10 pictures, each drawn on demand. Shared helpers: th_lib.h. */
#include "th_lib.h"

static void p01(void){
 frame("01_big_bang","BIG BANG","13.8 billion years",0,0,0);
 gfx_hline(8,176,32,1);
 for(int x=8;x<=176;x++){double u=(x-8)/168.0,h=2+22*pow(u,.55);if(x>8){ln(x-1,32-(2+22*pow((x-9)/168.0,.55)),x,32-h,2);ln(x-1,32+(2+22*pow((x-9)/168.0,.55)),x,32+h,2);}}
 disc(8,32,2,2);dline(38,10,38,54,1);dline(100,10,100,54,1);
 S(12,11,"inflation");S(70,11,"CMB");S(128,11,"stars");SR(190,55,"now");S(12,55,"hot, dense start");
}
static void p02(void){
 frame("02_inflation","INFLATION","Guth 1981",0,0,0);
 gfx_hline(16,184,52,2);gfx_vline(16,10,52,2);
 {double qx=0,qy=0;for(int x=16;x<=184;x++){double u=(x-16)/168.0,y=u<.15?52-u*40:u<.3?52-6-(u-.15)*230:52-40.5-(u-.3)*9;if(x>16)ln(qx,qy,x,y,2);qx=x;qy=y;}}
 S(22,12,"size");SR(184,55,"time");S(70,20,"1e26 times larger");S(70,29,"in under 1e-32 s");
 dline(16+25,10,16+25,52,1);dline(16+50,10,16+50,52,1);
}
static void p03(void){
 frame("03_cmb","MICROWAVE BACKGROUND","2.725 K",0,0,0);
 ell(96,32,82,21,2);
 for(int y=14;y<=50;y++)for(int x=16;x<=176;x++){double e=pow((x-96)/82.0,2)+pow((y-32)/21.0,2);if(e>.95)continue;double v=sin(x*.31+sin(y*.7))+sin(y*.5+x*.13)+sin((x+y)*.23);if(v>.9&&((x+y)&1)==0)px(x,y,2);else if(v>.2&&((x*3+y)%5==0))px(x,y,1);}
 S(2,57,"tiny 1 in 100,000 ripples");
}
static void p04(void){
 frame("04_hubble","HUBBLE'S LAW","1929",0,0,0);
 gfx_hline(16,184,52,2);gfx_vline(16,10,52,2);ln(16,52,176,14,1);
 for(int i=0;i<14;i++){double d=i/13.0,v=d+((rn(100)-50)/600.0);disc(lround(24+d*148),lround(50-v*36),1,2);}
 S(22,12,"speed away");SR(184,55,"distance");S(100,32,"v = H0 d");S(100,41,"H0 ~ 70 km/s/Mpc");
}
static void p05(void){
 frame("05_redshift","REDSHIFT","space stretches light",0,0,0);
 double q=0,r=0;for(int x=8;x<=184;x++){double y=24-5*sin(x*.9),z=47-5*sin(x*.35);if(x>8){ln(x-1,q,x,y,2);ln(x-1,r,x,z,2);}q=y;r=z;}
 S(8,10,"light leaves a galaxy");S(8,34,"stretched on the way: redder");gfx_tri(176,28,1,2,2);
}
static void p06(void){
 frame("06_dark_matter","DARK MATTER","rotation curves",0,0,0);
 gfx_hline(16,150,52,2);gfx_vline(16,10,52,2);
 {double qx=0,qy=0,rx=0,ry=0;for(int x=16;x<=150;x++){double r=(x-16)/134.0*5+.02,v=r<1?r*30:30/sqrt(r)*1.0,o=r<1?r*30:30;v=r<1?r*30:30*pow(r,-.5);o=r<1?r*30:30+2*log(r);double Y=52-v*1.0,O=52-o*1.0;if(x>16){ln(qx,qy,x,Y,1);ln(rx,ry,x,O,2);}qx=x;qy=Y;rx=x;ry=O;}}
 S(24,11,"flat: seen");S(70,38,"falling: stars");S(70,47,"and gas only");
 ell(168,30,16,6,2);disc(168,30,2,2);for(int i=0;i<20;i++){double t=rn(628)/100.0;px(lround(168+25*cos(t)),lround(30+10*sin(t)),1);}
}
static void p07(void){
 frame("07_expansion","EXPANSION HISTORY","acceleration",0,0,0);
 gfx_hline(16,184,52,2);gfx_vline(16,10,52,2);
 {double qx=0,qy=0,rx=0,ry=0;for(int x=16;x<=184;x++){double t=(x-16)/168.0,a=pow(t,.667),b=t<.6?pow(t,.667):pow(.6,.667)*exp(1.35*(t-.6));double A=52-a*36,B=52-b*36*1.0;if(B<10)B=10;if(x>16){ln(qx,qy,x,A,1);ln(rx,ry,x,B,2);}qx=x;qy=A;rx=x;ry=B;}}
 S(24,12,"dark energy: speeding up");S(86,46,"matter only: slowing");
}
static void p08(void){
 frame("08_composition","WHAT THE UNIVERSE IS","Planck 2018",0,0,0);
 int cx=48,cy=34,R=22;ell(cx,cy,R,R,2);
 double a1=2*PI*.683,a2=a1+2*PI*.268;ln(cx,cy,cx+R,cy,2);ln(cx,cy,cx+R*cos(a1),cy+R*sin(a1),2);ln(cx,cy,cx+R*cos(a2),cy+R*sin(a2),2);
 for(int y=-R;y<=R;y++)for(int x=-R;x<=R;x++){if(x*x+y*y>R*R-3)continue;double a=atan2(y,x);if(a<0)a+=2*PI;if(a>a2)px(cx+x,cy+y,2);else if(a>a1){if(((x+y)&1)==0)px(cx+x,cy+y,2);}else if((x%3==0)&&(y%3==0))px(cx+x,cy+y,2);}
 S(86,14,"68% dark energy");S(86,25,"27% dark matter");S(86,36,"5% atoms and");S(86,44,"everything we see");
}
static void p09(void){
 frame("09_nucleosynthesis","FIRST ELEMENTS","3 minutes",0,0,0);
 const char*nm[4]={"hydrogen","helium","lithium","trace"};int w[4]={150,50,2,1};const char*pc[4]={"75%","25%","~1e-9",""};
 for(int i=0;i<3;i++){int y=14+i*14;S(4,y+2,nm[i]);gfx_rect(54,y,(int)(w[i]*.6)+2,9,2);gfx_fill(54,y,(int)(w[i]*.6)+1,9,2);S(54+(int)(w[i]*.6)+6,y+2,pc[i]);}
 S(2,57,"by mass, before any star existed");(void)nm[3];(void)w[3];(void)pc[3];
}
static void p10(void){
 frame("10_fate","FATE OF THE UNIVERSE","three endings",0,0,0);
 gfx_hline(14,184,54,2);gfx_vline(14,10,54,2);
 for(int k=0;k<3;k++){double qx=0,qy=0;for(int x=14;x<=184;x++){double t=(x-14)/170.0,y=k==0?52-(14*t+38*pow(t,5)):k==1?52-30*(1-exp(-3*t)):52-36*sin(PI*t);if(y<10)y=10;if(x>14)ln(qx,qy,x,y,k==1?1:2);qx=x;qy=y;}}
 S(186-5,8+4,"1");S(186-5,24,"2");S(186-5,46,"3");S(22,12,"1 Big Rip");S(22,21,"2 Big Freeze");S(22,30,"3 Big Crunch");
}
static void (*const PIC[])(void)={p01,p02,p03,p04,p05,p06,p07,p08,p09,p10};
void th_art_cosmo(int i){th_begin(i);PIC[i]();}
