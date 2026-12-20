/* Theories > Euclid: 16 pictures, each drawn on demand (no picture cache). Shared helpers: th_lib.h. */
#include "th_lib.h"

static void carc(double cx,double cy,double r,double a0,double a1,int c){int n=(int)(fabs(a1-a0)*r*2)+8;for(int i=0;i<=n;i++){double a=a0+(a1-a0)*i/n;px(lround(cx+r*cos(a)),lround(cy+r*sin(a)),c);}}
static void sq(int x,int y,int w,int h,double v){for(int j=0;j<h;j++)for(int i=0;i<w;i++)lit(x+i,y+j,v);gfx_rect(x,y,w,h,0);}
static void quad(double x0,double y0,double x1,double y1,double x2,double y2,double x3,double y3,double v,int c){
 for(int y=0;y<64;y++)for(int x=0;x<192;x++){double p[4][2]={{x0,y0},{x1,y1},{x2,y2},{x3,y3}};int in=1,sg=0;
  for(int k=0;k<4;k++){double ax=p[k][0],ay=p[k][1],bx=p[(k+1)%4][0],by=p[(k+1)%4][1],cr=(bx-ax)*(y+.5-ay)-(by-ay)*(x+.5-ax);if(cr!=0){int s=cr>0?1:-1;if(sg&&s!=sg)in=0;sg=s;}}
  if(in)lit(x,y,v);}
 ln(x0,y0,x1,y1,c);ln(x1,y1,x2,y2,c);ln(x2,y2,x3,y3,c);ln(x3,y3,x0,y0,c);}
static void solid(double cx,double cy,double sc,double v[][3],int n,double yaw,double pit){
 double P[24][3],ml=0;for(int i=0;i<n;i++){double x=v[i][0],y=v[i][1],z=v[i][2],l=sqrt(x*x+y*y+z*z);if(l>ml)ml=l;}
 for(int i=0;i<n;i++){double x=v[i][0]/ml,y=v[i][1]/ml,z=v[i][2]/ml,x1=x*cos(yaw)+z*sin(yaw),z1=-x*sin(yaw)+z*cos(yaw),y1=y*cos(pit)-z1*sin(pit),z2=y*sin(pit)+z1*cos(pit);P[i][0]=x1;P[i][1]=y1;P[i][2]=z2;}
 double md=1e9;for(int i=0;i<n;i++)for(int j=i+1;j<n;j++){double d=0;for(int k=0;k<3;k++)d+=(v[i][k]-v[j][k])*(v[i][k]-v[j][k]);if(d<md)md=d;}
 for(int i=0;i<n;i++)for(int j=i+1;j<n;j++){double d=0;for(int k=0;k<3;k++)d+=(v[i][k]-v[j][k])*(v[i][k]-v[j][k]);if(d<md*1.01)ln(cx+sc*P[i][0],cy-sc*P[i][1],cx+sc*P[j][0],cy-sc*P[j][1],(P[i][2]+P[j][2])<0?1:0);}}

static void p01(void){
 /* 01 about Euclid */
 frame("01_about","EUCLID","geometry","BACK","","NEXT");
 kv(0,"Lived","c. 300 BC");kv(1,"City","Alexandria");kv(2,"Famous for","The Elements");sel(2);
}

static void p02(void){
 /* 02 the Elements */
 frame("02_elements","THE ELEMENTS","13 books",0,0,0);
 {const char*gl[5]={"plane","ratio","numbers","X","solids"};int g0[5]={0,4,6,9,10},g1[5]={3,5,8,9,12};double lv[5]={.12,.3,.55,.8,1};
  for(int i=0;i<13;i++){int x=8+(int)lround(i*13.7);char b[4];sq(x,16,12,22,0);for(int g=0;g<5;g++)if(i>=g0[g]&&i<=g1[g])for(int y=0;y<22;y++)for(int xx=0;xx<12;xx++)if(lv[g]>0)lit(x+xx,16+y,1-lv[g]*.9);
   gfx_rect(x,16,12,22,2);sprintf(b,"%d",i+1);S(x+6-TW(s_,b)/2,41,b);}
  for(int g=0;g<5;g++){int xa=8+(int)lround(g0[g]*13.7),xb=8+(int)lround(g1[g]*13.7)+12;gfx_hline(xa,xb,51,2);S((xa+xb)/2-TW(s_,gl[g])/2,53,gl[g]);}}
}

static void p03(void){
 /* 03 five postulates */
 frame("03_postulates","FIVE POSTULATES","Book I",0,0,0);
 {const char*t[5]={"1  A line through two points","2  Extend a line without end","3  A circle: any centre, radius","4  All right angles are equal","5  The parallel postulate"};for(int i=0;i<5;i++)S(4,12+i*9,t[i]);gfx_invert(0,11+4*9,192,9);}
}

static void p04(void){
 /* 04 equilateral triangle */
 sky("04_equilateral",15);
 {double ax=34,bx=64,y=46,r=30,cx=49,cy=y-r*sqrt(3)/2;carc(ax,y,r,-PI,0,1);carc(bx,y,r,-PI,0,1);ln(ax,y,bx,y,0);ln(ax,y,cx,cy,0);ln(bx,y,cx,cy,0);
  disc(lround(ax),y,2,0);disc(lround(bx),y,2,0);disc(lround(cx),lround(cy),2,0);W(26,50,"A");W(64,50,"B");W(46,8,"C");}
 W(108,10,"Book I, prop. 1");W(108,24,"equal circles");W(108,36,"meet at the");W(108,48,"third corner");
}

static void p05(void){
 /* 05 perpendicular bisector */
 sky("05_bisector",15);
 {double ax=37,bx=73,y=34,r=30;ell(ax,y,r,r,1);ell(bx,y,r,r,1);ln(ax,y,bx,y,0);dline(55,6,55,62,0);disc(lround(ax),y,2,0);disc(lround(bx),y,2,0);disc(55,10,2,0);disc(55,58,2,0);
  gfx_rect(55,29,5,5,0);W(26,38,"A");W(75,38,"B");}
 W(112,10,"Book I, prop.10");W(112,24,"equal circles");W(112,36,"cross twice;");W(112,48,"line = bisector");
}

static void p06(void){
 /* 06 Pythagoras */
 sky("06_pythagoras",15);
 {double Cx=52,Cy=42,Bx=72,By=42,Ax=52,Ay=27;ln(Ax,Ay,Bx,By,0);ln(Cx,Cy,Bx,By,0);ln(Cx,Cy,Ax,Ay,0);
  sq(52,42,20,20,.5);sq(37,27,15,15,.25);quad(Ax,Ay,Bx,By,Bx+15,By-20,Ax+15,Ay-20,.75,0);}
 W(100,8,"Book I, prop. 47");W(100,22,"a² + b² = c²");W(100,36,"3² + 4² = 5²");W(100,50,"9 + 16 = 25");
}

static void p07(void){
 /* 07 angle sum */
 sky("07_angle_sum",12);W(3,2,"I.32  ANGLE SUM");
 {double Ax=40,Ay=50,Bx=120,By=50,Cx=80,Cy=18;ln(Ax,Ay,Bx,By,0);ln(Ax,Ay,Cx,Cy,0);ln(Bx,By,Cx,Cy,0);dline(22,18,150,18,1);
  carc(Ax,Ay,10,-.675,0,0);carc(Bx,By,10,PI,PI+.675,0);carc(Cx,Cy,10,PI-0.0,PI-.675,0);carc(Cx,Cy,10,0,.675,0);carc(Cx,Cy,6,.675,2.466,0);
  W(52,44,"a");W(104,44,"b");W(80,25,"c");W(60,22,"a");W(96,22,"b");}
 W(3,56,"a + b + c = 180° (a straight line)");
}

static void p08(void){
 /* 08 inscribed angle */
 sky("08_thales",15);
 {double cx=70,cy=34,r=24,a=-1.9,Px=cx+r*cos(a),Py=cy+r*sin(a);ell(cx,cy,r,r,0);ln(cx-r,cy,cx+r,cy,1);ln(cx-r,cy,Px,Py,0);ln(cx+r,cy,Px,Py,0);
  disc(lround(cx-r),lround(cy),2,0);disc(lround(cx+r),lround(cy),2,0);disc(lround(Px),lround(Py),2,0);gfx_rect(lround(Px)+1,lround(Py)+1,5,5,0);}
 W(108,10,"III.31:");W(108,24,"angle in a");W(108,36,"semicircle is");W(108,48,"a right angle");
}

static void p09(void){
 /* 09 Euclid's algorithm */
 frame("09_gcd","EUCLID'S ALGORITHM","gcd(252, 105)",0,0,0);
 T(3,12,"252 = 2×105 + 42");T(3,24,"105 = 2×42 + 21");T(3,36,"42 = 2×21 + 0");T(3,48,"gcd = 21");gfx_invert(0,47,100,12);
 sq(100,14,35,35,.15);sq(135,14,35,35,.15);sq(170,14,14,14,.5);sq(170,28,14,14,.5);sq(170,42,7,7,.8);sq(177,42,7,7,.8);
}

static void p10(void){
 /* 10 infinite primes */
 frame("10_primes","INFINITE PRIMES","IX.20",0,0,0);
 {int isp[42]={0};for(int n=2;n<=41;n++){int p=1;for(int d=2;d*d<=n;d++)if(n%d==0)p=0;isp[n]=p;}
  for(int n=2;n<=41;n++){int k=n-2,x=6+(k%10)*18,y=12+(k/10)*10;char b[4];sprintf(b,"%d",n);S(x,y,b);if(isp[n])gfx_invert(x-2,y-1,TW(s_,b)+3,9);}}
 S(3,55,"2×3×5×7 + 1 = 211: a new prime");
}

static void p11(void){
 /* 11 perfect numbers */
 frame("11_perfect","PERFECT NUMBERS","2^(p-1)(2^p-1)",0,0,0);
 {const char*a[4]={"6 = 2 × 3","28 = 4 × 7","496 = 16 × 31","8128 = 64 × 127"},*b[4]={"p = 2","p = 3","p = 5","p = 7"};for(int i=0;i<4;i++){T(3,12+i*11,a[i]);TR(188,12+i*11,b[i]);}gfx_invert(0,11,192,11);}
}

static void p12(void){
 /* 12 root 2 */
 sky("12_root2",15);
 gfx_rect(30,12,40,40,0);ln(30,52,70,12,0);W(46,54,"1");W(22,30,"1");W(52,26,"√2");
 W(100,8,"√2 = 1.41421...");W(100,22,"no fraction a/b");W(100,36,"equals it exactly");W(100,50,"(Book X)");
}

static void p13(void){
 /* 13 pentagon and phi */
 sky("13_pentagon",15);
 {double vx[5],vy[5];for(int k=0;k<5;k++){double a=-PI/2+k*2*PI/5;vx[k]=50+24*cos(a);vy[k]=34+24*sin(a);}
  for(int k=0;k<5;k++){ln(vx[k],vy[k],vx[(k+1)%5],vy[(k+1)%5],0);ln(vx[k],vy[k],vx[(k+2)%5],vy[(k+2)%5],1);}for(int k=0;k<5;k++)disc(lround(vx[k]),lround(vy[k]),1,0);}
 W(100,8,"diagonal / side");W(100,22,"= 1.618...");W(100,36,"the golden ratio");W(100,50,"(Books IV, VI)");
}

static void p14(void){
 /* 14 circles and spheres */
 sky("14_circles",15);W(3,2,"BOOK XII: CIRCLES, SPHERES");
 sq(14,24,12,12,.2);ell(20,30,6,6,0);sq(36,18,24,24,.2);ell(48,30,12,12,0);W(8,48,"area 1 : 4");
 ball(110,30,6,0,-.5,.8);ball(144,30,12,0,-.5,.8);W(100,48,"volume 1 : 8");W(60,56,"diameter doubles");
}

static void p15(void){
 /* 15 five solids */
 sky("15_platonic",10);W(3,2,"BOOK XIII: FIVE SOLIDS (FACES)");
 {double ph=(1+sqrt(5))/2,ip=1/ph;
  double T4[4][3]={{1,1,1},{1,-1,-1},{-1,1,-1},{-1,-1,1}};
  double C8[8][3];for(int i=0;i<8;i++){C8[i][0]=i&1?1:-1;C8[i][1]=i&2?1:-1;C8[i][2]=i&4?1:-1;}
  double O6[6][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
  double D20[20][3];int n=0;for(int i=0;i<8;i++){D20[n][0]=i&1?1:-1;D20[n][1]=i&2?1:-1;D20[n][2]=i&4?1:-1;n++;}
  for(int s=-1;s<=1;s+=2)for(int t=-1;t<=1;t+=2){D20[n][0]=0;D20[n][1]=s*ip;D20[n][2]=t*ph;n++;D20[n][0]=s*ip;D20[n][1]=t*ph;D20[n][2]=0;n++;D20[n][0]=s*ph;D20[n][1]=0;D20[n][2]=t*ip;n++;}
  double I12[12][3];n=0;for(int s=-1;s<=1;s+=2)for(int t=-1;t<=1;t+=2){I12[n][0]=0;I12[n][1]=s;I12[n][2]=t*ph;n++;I12[n][0]=s;I12[n][1]=t*ph;I12[n][2]=0;n++;I12[n][0]=s*ph;I12[n][1]=0;I12[n][2]=t;n++;}
  const char*nm[5]={"tetra","cube","octa","dodeca","icosa"},*fc[5]={"4","6","8","12","20"};
  solid(20,30,15,T4,4,.6,.45);solid(58,30,15,C8,8,.6,.45);solid(96,30,16,O6,6,.6,.45);solid(134,30,16,D20,20,.6,.45);solid(172,30,16,I12,12,.6,.45);
  for(int i=0;i<5;i++){int cx=20+i*38;W(cx-TW(s_,nm[i])/2,48,nm[i]);W(cx-TW(s_,fc[i])/2,56,fc[i]);}}
}

static void p16(void){
 /* 16 other geometries */
 sky("16_non_euclid",10);W(3,2,"DROP THE 5TH POSTULATE");
 ln(14,46,50,46,0);ln(50,46,32,14,0);ln(32,14,14,46,0);
 ell(96,30,22,22,1);bez(96,10,78,26,78,28,80,44,0);bez(96,10,114,26,114,28,112,44,0);bez(80,44,96,52,96,52,112,44,0);
 ell(160,30,22,22,0);bez(160,12,162,28,162,28,176,42,0);bez(160,12,158,28,158,28,144,42,0);bez(144,42,160,34,160,34,176,42,0);
 W(14,54,"= 180°");W(78,54,"> 180°");W(142,54,"< 180°");
}

static void (*const PIC[])(void) = {p01,p02,p03,p04,p05,p06,p07,p08,p09,p10,p11,p12,p13,p14,p15,p16};

void th_art_euclid(int i){ th_begin(i); PIC[i](); }
