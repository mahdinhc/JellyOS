/* Theories > String Theory: 18 pictures, each drawn on demand (no picture cache). Shared helpers: th_lib.h. */
#include "th_lib.h"

static void pp(double u,double v,double*x,double*y){*x=10+u*92+v*30;*y=50-v*18;}
static void patch(int n,int k1,int k2,double al,double yaw,double pit,double S,double cx,double cy){
 for(int fam=0;fam<2;fam++)for(int q=0;q<=3;q++){
  double qx=0,qy=0;
  for(int i=0;i<=20;i++){
   double u=i/20.0,x=fam?PI/2*q/3:PI/2*u,y=fam?-1+2*u:-1+2.0*q/3;
   double complex w=x+I*y,z1=cexp(2*PI*I*k1/n)*cpow(ccos(w),2.0/n),z2=cexp(2*PI*I*k2/n)*cpow(csin(w),2.0/n);
   double X=creal(z1),Y=creal(z2),Z=cos(al)*cimag(z1)+sin(al)*cimag(z2);
   double x1=X*cos(yaw)-Y*sin(yaw),y1=X*sin(yaw)+Y*cos(yaw),z=Z*cos(pit)-y1*sin(pit),d=y1*cos(pit)+Z*sin(pit);
   double sx=cx+S*x1,sy=cy-S*z;
   if(i)ln(qx,qy,sx,sy,d<0?0:1);
   qx=sx;qy=sy;}}}
static void geo(double cx,double cy,double R,double a,double b,int c){
 double Ax=cos(a),Ay=sin(a),Bx=cos(b),By=sin(b),dl=acos(Ax*Bx+Ay*By),Mx=Ax+Bx,My=Ay+By,ml=hypot(Mx,My);
 Mx/=ml;My/=ml;double k=1/cos(dl/2),Cx=Mx*k,Cy=My*k,rho=tan(dl/2);
 double ta=atan2(Ay-Cy,Ax-Cx),tb=atan2(By-Cy,Bx-Cx),d=tb-ta;while(d>PI)d-=2*PI;while(d<-PI)d+=2*PI;
 arc(cx+R*Cx,cy+R*Cy,R*rho,R*rho,ta,ta+d,c);}

static void p01(void){
 /* 01 point versus string */
 card("01_point_vs_string","STRING THEORY","particles are","tiny loops","~10^-35 m");
 disc(16,28,3,0);W(7,41,"point");ln(28,28,42,28,0);gfx_tri(42,25,3,3,0);
 wig(66,28,10,3,2.2,0,1);wig(66,28,10,3,2.2,1.0,0);W(52,44,"string");
}

static void p02(void){
 /* 02 zoom into matter */
 sky("02_zoom_in",30);W(3,2,"ZOOM IN  (size in metres)");
 {const char*nm[5]={"apple","atom","nucleus","quark","string"},*sz[5]={"0.1","1e-10","1e-15","1e-18","1e-35"};
  for(int i=0;i<5;i++){int cx=20+i*38;if(i<4)gfx_tri(cx+17,24,3,3,1);
   W(cx-TW(s_,nm[i])/2,44,nm[i]);W(cx-TW(s_,sz[i])/2,53,sz[i]);}
  ball(20,28,8,0,-.5,.8);ln(20,19,23,13,0);ln(23,13,26,15,0);
  disc(58,28,2,0);rell(58,28,12,4,0,0);rell(58,28,12,4,1.05,0);rell(58,28,12,4,-1.05,0);px(69,26,0);px(52,18,0);px(52,38,0);
  for(int k=0;k<12;k++){int x=96-5+rn(10),y=28-5+rn(10);gfx_fill(x,y,2,2,k&1?0:1);}ell(96,28,8,8,1);
  ell(134,28,10,10,1);disc(134,22,2,0);disc(128,32,2,0);disc(140,32,2,0);ln(134,22,128,32,1);ln(134,22,140,32,1);ln(128,32,140,32,1);
  wig(172,28,7,3,1.8,0,0);}
}

static void p03(void){
 /* 03 vibrating open string */
 frame("03_open_modes","VIBRATING STRING","open ends fixed",0,0,0);
 for(int n=1;n<=4;n++){int yc=17+(n-1)*13;char b[8];
  double qx=30,qy=yc,rx=30,ry=yc;
  for(int i=0;i<=136;i++){double u=i/136.0,s=sin(n*PI*u)*5;double x=30+i;
   if(i){ln(qx,qy,x,yc-s,2);ln(rx,ry,x,yc+s,1);}qx=x;qy=yc-s;rx=x;ry=yc+s;}
  disc(30,yc,1,2);disc(166,yc,1,2);sprintf(b,"n=%d",n);S(3,yc-3,b);sprintf(b,"%dx",n);SR(189,yc-3,b);}
}

static void p04(void){
 /* 04 closed string modes */
 sky("04_closed_modes",28);W(3,2,"CLOSED STRING MODES");
 {int nn[4]={2,3,4,6};for(int i=0;i<4;i++){int cx=24+i*48;char b[8];wig(cx,31,13,nn[i],4,PI/nn[i],1);wig(cx,31,13,nn[i],4,0,0);sprintf(b,"n=%d",nn[i]);W(cx-10,53,b);}}
}

static void p05(void){
 /* 05 worldline and worldsheet */
 sky("05_worldsheet",24);W(3,2,"WORLDLINES AND WORLDSHEETS");
 ln(28,50,28,14,0);ln(29,50,29,14,0);disc(28,50,2,0);disc(28,14,2,0);gfx_tri(25,9,0,3,0);W(2,54,"worldline");
 {double cx=124;for(int k=0;k<14;k++){double ph=2*PI*k/14,qx=0,qy=0;for(int i=0;i<=24;i++){double y=14+i*32/24.0,r=13+3*sin((y-14)/32*2*PI*1.5),x=cx+r*cos(ph),ys=y+.3*r*sin(ph);if(i)ln(qx,qy,x,ys,sin(ph)>0?0:1);qx=x;qy=ys;}}
  for(int j=0;j<3;j++){double y=14+j*16,r=13+3*sin((y-14)/32*2*PI*1.5);arc(cx,y,r,.3*r,0,PI,j==1?1:0);arc(cx,y,r,.3*r,PI,2*PI,1);}
  gfx_tri(150,8,0,3,0);W(98,54,"worldsheet");}
}

static void p06(void){
 /* 06 splitting */
 sky("06_splitting",28);W(3,2,"INTERACTION");
 ln(8,48,46,31,0);ln(46,31,88,14,0);ln(46,31,88,48,0);disc(46,31,2,0);W(6,54,"point: sharp vertex");
 bez(127,48,127,36,112,36,112,14,0);bez(153,48,153,36,168,36,168,14,0);
 bez(126,14,126,26,140,30,140,30,0);bez(154,14,154,26,140,30,140,30,0);
 ell(140,48,13,3,0);ell(119,14,7,2.5,0);ell(161,14,7,2.5,0);W(112,54,"string: smooth");
}

static void p07(void){
 /* 07 hidden dimensions */
 sky("07_hidden_dims",20);W(3,2,"HIDDEN DIMENSIONS");W(130,2,"10 = 4 + 6");
 gfx_hline(6,186,18,0);ell(150,18,4,4,0);dline(147,21,118,33,1);dline(153,21,182,33,1);W(6,22,"far: a line");
 gfx_hline(6,186,33,0);gfx_hline(6,186,47,0);
 for(int x=14;x<190;x+=16){arc(x,40,2.5,7,PI/2,3*PI/2,0);arc(x,40,2.5,7,-PI/2,PI/2,1);}
 disc(94,31,2,0);arc(94,40,3,9,-PI/2,PI/2,0);gfx_tri(92,48,1,3,0);W(6,53,"near: tiny circle at each point");
}

static void p08(void){
 /* 08 Calabi-Yau */
 card("08_calabi_yau","CALABI-YAU","6 hidden dims","shape sets physics","5-fold slice shown");
 for(int a=0;a<5;a++)for(int b=0;b<5;b++)patch(5,a,b,PI/4,.7,.55,17,44,33);
}

static void p09(void){
 /* 09 T-duality */
 frame("09_t_duality","T-DUALITY","R ↔ 1/R","small R","same physics","large R");
 gfx_hline(8,184,52,1);dline(96,12,96,52,1);
 ln(14,14,178,50,2);ln(14,15,178,51,2);ln(14,50,178,14,2);ln(14,51,178,15,2);
 disc(96,32,3,2);disc(96,32,1,0);S(24,22,"n/R");S(150,23,"wR");S(70,11,"self-dual R=1");
}

static void p10(void){
 /* 10 five theories, one parent */
 sky("10_m_theory",25);
 {const char*nm[5]={"HE","HO","I","IIB","IIA"},*lb[5]={"T","S","Ω","T",""};double vx[5],vy[5],cx=48,cy=33,R=22;
  for(int k=0;k<5;k++){double a=-PI/2+k*2*PI/5;vx[k]=cx+R*cos(a);vy[k]=cy+R*sin(a);ln(cx,cy,vx[k],vy[k],1);}
  for(int k=0;k<5;k++){int j=(k+1)%5;if(k==4)dline(vx[k],vy[k],vx[j],vy[j],0);else ln(vx[k],vy[k],vx[j],vy[j],0);
   double mx=(vx[k]+vx[j])/2,my=(vy[k]+vy[j])/2,ox=mx-cx,oy=my-cy,ol=hypot(ox,oy);if(lb[k][0])W(lround(mx+ox/ol*8)-2,lround(my+oy/ol*8)-3,lb[k]);}
  disc(cx,cy,6,0);T(cx-2,cy-5,"M");
  for(int k=0;k<5;k++){int w=TW(s_,nm[k])+4;gfx_fill(lround(vx[k])-w/2,lround(vy[k])-4,w,9,0);S(lround(vx[k])-w/2+2,lround(vy[k])-3,nm[k]);}
  W(112,4,"M-THEORY");W(112,18,"11 dimensions");W(112,32,"5 string limits");W(112,46,"S, T dualities");}
}

static void p11(void){
 /* 11 D-branes */
 sky("11_d_branes",22);W(3,2,"D-BRANE");
 for(int i=0;i<=8;i++){double x0,y0,x1,y1;pp(i/8.0,0,&x0,&y0);pp(i/8.0,1,&x1,&y1);ln(x0,y0,x1,y1,(i==0||i==8)?0:1);}
 for(int j=0;j<=4;j++){double x0,y0,x1,y1;pp(0,j/4.0,&x0,&y0);pp(1,j/4.0,&x1,&y1);ln(x0,y0,x1,y1,(j==0||j==4)?0:1);}
 {double s[4][5]={{.2,.3,.5,.35,6},{.55,.5,.9,.8,8},{.3,.75,.15,.2,7},{.7,.1,.95,.3,5}};
  for(int k=0;k<4;k++){double x0,y0,x1,y1,qx=0,qy=0;pp(s[k][0],s[k][1],&x0,&y0);pp(s[k][2],s[k][3],&x1,&y1);
   for(int i=0;i<=30;i++){double t=i/30.0,x=x0+(x1-x0)*t,y=y0+(y1-y0)*t-s[k][4]*sin(PI*t)+1.3*sin(t*PI*7)*sin(PI*t);if(i)ln(qx,qy,x,y,0);qx=x;qy=y;}
   disc(lround(x0),lround(y0),1,0);disc(lround(x1),lround(y1),1,0);}}
 wig(166,22,9,3,2,0,0);W(128,40,"closed: free");W(3,56,"open strings end on a brane");
}

static void p12(void){
 /* 12 brane world */
 card("12_brane_world","BRANE WORLD","we live on","a 3D sheet","gravity leaks");
 gfx_fill(4,16,84,3,0);gfx_fill(4,51,84,2,1);ball(16,10,5,2,-.5,.8);ball(70,47,4,0,-.4,.8);
 for(int i=0;i<3;i++){int cx=38+i*17;arc(cx,16,5,5,PI,2*PI,0);disc(cx-5,16,1,0);disc(cx+5,16,1,0);}
 dline(30,22,60,43,1);wig(36,27,5,2,1.2,0,1);wig(47,35,5,2,1.2,0,1);wig(59,43,5,2,1.2,0,0);gfx_tri(66,40,1,3,0);
 W(4,30,"bulk");W(4,56,"hidden brane");
}

static void p13(void){
 /* 13 scale ladder */
 frame("13_scale_ladder","SCALE LADDER","metres",0,0,0);
 {double lg[6]={0,-5,-10,-15,-19,-34.8};const char*nm[6]={"1 m","cell","atom","proton","LHC","Planck"},*ex[6]={"","1e-5","1e-10","1e-15","1e-19","1e-35"};
  double ppd=176/35.0;int xl=8+(int)(19*ppd),xp=8+(int)(34.8*ppd);
  for(int y=29;y<36;y++)for(int x=xl;x<=xp;x++)lit(x,y,.5);gfx_hline(8,184,32,2);
  for(int d=0;d<=35;d++){int x=8+(int)lround(d*ppd);gfx_vline(x,d%5?31:29,d%5?33:35,2);}
  for(int i=0;i<6;i++){int x=8+(int)lround(-lg[i]*ppd),w=TW(s_,nm[i]),w2=TW(s_,ex[i]);gfx_fill(x-1,28,3,9,2);
   int y=(i%2==0)?12:40;int tx=x-w/2;if(i==0)tx=2;if(i==5)tx=190-w;int ex_=x-w2/2;if(i==5)ex_=190-w2;
   S(tx,y,nm[i]);if(ex[i][0])S(ex_,y+9,ex[i]);}
  S(126,12,"16 decades");S(116,40,"untested");}
}

static void p14(void){
 /* 14 black hole entropy */
 sky("14_bh_entropy",25);
 arc(44,35,40,9,PI,2*PI,0);
 for(int y=-25;y<=25;y++)for(int x=-25;x<=25;x++){double nx=x/25.0,ny=y/25.0,q=1-nx*nx-ny*ny;if(q<0)continue;double nz=sqrt(q),lon=atan2(nx,nz),lat=asin(ny);
  double fu=(lon+PI)/(2*PI)*12,fv=(lat+PI/2)/PI*8;int i=(int)floor(fu),j=(int)floor(fv);fu-=i;fv-=j;
  unsigned h=(unsigned)(i*7+j*13+((i*j)^5))*2654435761u;int bit=(h>>11)&1;
  if(fu<.1||fv<.12)gfx_px(44+x,35+y,1);else if(bit)lit(44+x,35+y,.55+.45*nz);else gfx_px(44+x,35+y,2);}
 ell(44,35,25,25,0);arc(44,35,40,9,0,PI,0);
 W(92,4,"BLACK HOLE");W(92,18,"entropy = area");W(92,32,"S = A / 4 lp²");W(92,46,"strings count states");
}

static void p15(void){
 /* 15 holography */
 sky("15_holography",0);
 {double cx=48,cy=32,R=29;ell(cx,cy,R,R,0);
  for(int k=0;k<3;k++){int step[3]={2,3,5},col[3]={0,1,1};for(int i=0;i<14;i++)geo(cx,cy,R,.2+2*PI*i/14,.2+2*PI*(i+step[k])/14,col[k]);}
  for(int i=0;i<14;i++){double a=.2+2*PI*i/14;gfx_fill(lround(cx+R*cos(a))-1,lround(cy+R*sin(a))-1,3,3,0);}
  disc(48,32,2,0);}
 W(92,4,"HOLOGRAPHY");W(92,18,"AdS / CFT");W(92,32,"edge: no gravity");W(92,46,"inside: gravity");
}

static void p16(void){
 /* 16 dimensions list */
 frame("16_dimensions","DIMENSIONS","spacetime","BACK","OPEN","NEXT");
 kv(0,"Bosonic string","26");kv(1,"Superstring","10");kv(2,"M-theory","11");sel(1);
}

static void p17(void){
 /* 17 Planck units */
 frame("17_planck_units","PLANCK UNITS","natural","BACK","COPY","NEXT");
 kv(0,"length","1.62e-35 m");kv(1,"time","5.39e-44 s");kv(2,"energy","1.22e19 GeV");sel(0);
}

static void p18(void){
 /* 18 energy gap */
 frame("18_energy_gap","ENERGY GAP","log scale",0,0,0);
 S(3,13,"LHC  1.4e4 GeV");bar(22,21);S(3,34,"Planck  1.2e19 GeV");bar(43,95);S(3,55,"about 1e15 times higher");
}

static void (*const PIC[])(void) = {p01,p02,p03,p04,p05,p06,p07,p08,p09,p10,p11,p12,p13,p14,p15,p16,p17,p18};

void th_art_string(int i){ th_begin(i); PIC[i](); }
