/* Theories > Dimensions: 11 pictures, each drawn on demand (no picture cache). Shared helpers: th_lib.h. */
#include "th_lib.h"

/* n-cube wireframe; dim 3 or 4; a,b rotation angles */
static void hc(int dim,double cx,double cy,double sc,double a,double b,int dots){
 int n=1<<dim;double P[16][3];
 for(int i=0;i<n;i++){double v[4];for(int k=0;k<4;k++)v[k]=(k<dim)?((i>>k&1)?1:-1):0;
  if(dim==4){double x=v[0]*cos(a)-v[3]*sin(a),w=v[0]*sin(a)+v[3]*cos(a);v[0]=x;v[3]=w;double z=v[2]*cos(b)-v[3]*sin(b);w=v[2]*sin(b)+v[3]*cos(b);v[2]=z;v[3]=w;double s=1/(2.4-v[3]);v[0]*=s*1.6;v[1]*=s*1.6;v[2]*=s*1.6;}
  double yaw=.6,pit=.5,x1=v[0]*cos(yaw)+v[2]*sin(yaw),z1=-v[0]*sin(yaw)+v[2]*cos(yaw),y1=v[1]*cos(pit)-z1*sin(pit),z2=v[1]*sin(pit)+z1*cos(pit);
  P[i][0]=x1;P[i][1]=y1;P[i][2]=z2;}
 double k=sc/(dim==4?1.9:1.5);
 for(int i=0;i<n;i++)for(int d=0;d<dim;d++){int j=i^(1<<d);if(j>i)ln(cx+k*P[i][0],cy-k*P[i][1],cx+k*P[j][0],cy-k*P[j][1],(P[i][2]+P[j][2])<0?1:0);}
 if(dots)for(int i=0;i<n;i++)disc(lround(cx+k*P[i][0]),lround(cy-k*P[i][1]),1,0);}

static void p01(void){
 /* 01 ladder */
 sky("01_ladder",15);W(3,2,"BUILDING DIMENSIONS");
 {const char*nm[5]={"0D","1D","2D","3D","4D"},*lb[5]={"point","line","square","cube","4-cube"};
  disc(20,28,3,0);ln(46,28,70,28,0);disc(46,28,1,0);disc(70,28,1,0);gfx_rect(88,20,16,16,0);
  hc(3,134,28,10,0,0,0);hc(4,172,28,11,.5,.4,0);
  for(int i=0;i<5;i++){int cx=20+i*38;W(cx-TW(s_,nm[i])/2,44,nm[i]);W(cx-TW(s_,lb[i])/2,54,lb[i]);if(i<4)gfx_tri(cx+17,26,3,3,1);}}
}

static void p02(void){
 /* 02 Flatland */
 sky("02_flatland",15);W(3,2,"FLATLAND: ONE DIMENSION DOWN");
 gfx_hline(0,191,32,1);
 {int cy[5]={18,25,32,39,46};const char*lb[5]={"none","small","big","small","none"};
  for(int i=0;i<5;i++){int cx=20+i*38;double d=fabs(cy[i]-32.0),r=7;ell(cx,cy[i],r,r,0);if(d<r){int h=(int)lround(sqrt(r*r-d*d));gfx_fill(cx-h,31,2*h+1,3,0);}W(cx-TW(s_,lb[i])/2,54,lb[i]);}}
}

static void p03(void){
 /* 03 tesseract */
 sky("03_tesseract",10);W(3,2,"TESSERACT: A 4D CUBE");
 hc(4,50,34,26,.4,.3,1);hc(4,142,34,26,1.1,.9,1);W(3,56,"16 corners, 32 edges, 8 cubes");
}

static void p04(void){
 /* 04 spacetime */
 card("04_spacetime","SPACETIME 4D","3 space + 1 time","event = (x,y,z,t)","you move along t");
 ln(40,42,82,42,0);gfx_tri(80,39,3,3,0);ln(40,42,22,56,0);ln(40,42,40,8,0);gfx_tri(38,6,0,3,0);dline(40,42,72,12,0);gfx_tri(70,12,0,3,0);
 W(84,38,"x");W(14,54,"y");W(43,6,"z");W(74,8,"t");
}

static void p05(void){
 /* 05 hypercube counts */
 frame("05_counts","HYPERCUBE COUNTS","cube → 4-cube",0,0,0);
 {const char*a[4]={"corners","edges","faces","cells"},*b[4]={"8 → 16","12 → 32","6 → 24","1 → 8"};for(int i=0;i<4;i++){T(3,12+i*11,a[i]);TR(188,12+i*11,b[i]);}gfx_invert(0,45,192,11);}
}

static void p06(void){
 /* 06 fractal dimension */
 sky("06_fractal",10);
 for(int r=0;r<64;r++)for(int c=0;c<=r;c++)if((c&(r-c))==0)px(30+c-r/2,56-(63-r)*0+(r-63),0);
 W(100,8,"SIERPINSKI");W(100,22,"dimension 1.585");W(100,36,"= log 3 / log 2");W(100,50,"between 1D and 2D");
}

static void p07(void){
 /* 07 Kaluza-Klein */
 card("07_kaluza_klein","KALUZA-KLEIN","1921: 5th dimension","gravity + light","in one theory");
 gfx_hline(4,86,26,0);gfx_hline(4,86,42,0);for(int x=10;x<86;x+=14){arc(x,34,3,8,PI/2,3*PI/2,0);arc(x,34,3,8,-PI/2,PI/2,1);}
 disc(52,25,2,0);arc(52,34,3,9,-PI/2,PI/2,0);W(4,50,"curled circle");
}

static void p08(void){
 /* 08 why three */
 sky("08_why_three",15);W(3,2,"WHY 3 SPACE DIMENSIONS?");
 {double qx=0,qy=0;for(int i=0;i<=80;i++){double t=2*PI*i/80,r=18/(1+.5*cos(t));double x=62+r*cos(t)-6,y=34+r*sin(t)*.8;if(i)ln(qx,qy,x,y,0);qx=x;qy=y;}disc(56,34,3,0);}
 {double qx=0,qy=0;for(int i=0;i<=120;i++){double t=i*.14,r=24*exp(-t*.16),x=146+r*cos(t),y=34+r*sin(t)*.8;if(i)ln(qx,qy,x,y,0);qx=x;qy=y;}disc(146,34,3,0);}
 W(24,54,"3D: ellipse");W(120,54,"4D+: falls in");
}

static void p09(void){
 /* 09 shadows */
 sky("09_shadows",10);W(3,2,"SHADOWS FROM A HIGHER DIMENSION");
 hc(3,24,34,16,0,0,0);gfx_tri(46,31,3,3,1);
 for(int k=0;k<6;k++){double a=k*PI/3,b=(k+1)*PI/3;ln(72+14*cos(a),34+14*sin(a),72+14*cos(b),34+14*sin(b),0);}for(int k=0;k<6;k+=2)ln(72,34,72+14*cos(k*PI/3),34+14*sin(k*PI/3),1);
 hc(4,150,34,22,.8,.6,0);W(8,54,"3D cube: 2D shadow");W(106,54,"4D: a 3D shadow");
}

static void p10(void){
 /* 10 unfolded tesseract */
 sky("10_unfold",15);
 {int s=11,x=54;for(int i=0;i<4;i++)gfx_rect(x,8+i*s,s,s,0);gfx_rect(x-s,8+s,s,s,0);gfx_rect(x+s,8+s,s,s,0);
  for(int j=0;j<s;j++)for(int i=0;i<s;i++){lit(x-6+i-s*0,8+s*0+j-s,.0);}
  gfx_rect(x-6,8+s-6,s,s,1);gfx_rect(x+6,8+s+6,s,s,1);}
 W(100,10,"UNFOLDED 4-CUBE");W(100,24,"8 cubes in a cross");W(100,38,"fold them through");W(100,50,"4D to close it");
}

static void p11(void){
 /* 11 dimension list */
 frame("11_dim_list","DIMENSION LIST","how many?",0,0,0);
 {const char*a[5]={"Space","Spacetime","Kaluza-Klein","Superstrings","M-theory"},*b[5]={"3","4","5","10","11"};for(int i=0;i<5;i++){S(4,12+i*10,a[i]);SR(188,12+i*10,b[i]);}gfx_invert(0,11+30,192,10);}
}

static void (*const PIC[])(void) = {p01,p02,p03,p04,p05,p06,p07,p08,p09,p10,p11};

void th_art_dims(int i){ th_begin(i); PIC[i](); }
