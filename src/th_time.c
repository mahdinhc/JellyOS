/* Theories > Time: 18 pictures, each drawn on demand (no picture cache). Shared helpers: th_lib.h. */
#include "th_lib.h"

static double Ha(double t){double OL=.69,Om=.31,th=14.38;return cbrt(Om/OL)*pow(sinh(1.5*sqrt(OL)*t/th),2.0/3);}
static void br(double x,double y,int d,int mine_){if(d>=4)return;double sp[4]={10,8,5,3};
 for(int s=-1;s<=1;s+=2){double nx=x+44,ny=y+s*sp[d];int mine=mine_&&((d%2==0)?s<0:s>0);
  ln(x,y,nx,ny,mine?0:1);if(mine)ln(x,y+1,nx,ny+1,0);disc(lround(nx),lround(ny),mine?2:1,mine?0:1);br(nx,ny,d+1,mine);}}
static void ray(double x0,double y0,double x1,double y1,int c,int dash){if(dash)dline(x0,y0,x1,y1,c);else ln(x0,y0,x1,y1,c);}

static void p01(void){
 /* 01 time dilation numbers */
 frame("01_time_dilation","TIME DILATION","special relativity","v-","γ","v+");
 {double v[3]={.9,.99,.999};const char*vl[3]={"v = 0.9 c","v = 0.99 c","v = 0.999 c"};char b[24];
  for(int i=0;i<3;i++){sprintf(b,"γ = %.2f",1/sqrt(1-v[i]*v[i]));kv(i,vl[i],b);}sel(1);}
}

static void p02(void){
 /* 02 light clock */
 sky("02_light_clock",25);W(3,2,"LIGHT CLOCK");W(130,2,"t' = γ t");
 gfx_hline(14,46,14,0);gfx_hline(14,46,48,0);gfx_vline(30,16,46,1);gfx_tri(28,22,0,3,0);gfx_tri(28,38,1,3,0);W(8,54,"at rest");
 gfx_hline(90,186,14,0);gfx_hline(90,186,48,0);ln(96,48,138,14,0);ln(138,14,180,48,0);
 dline(96,14,96,48,1);dline(138,14,138,48,1);dline(180,14,180,48,1);gfx_tri(114,29,0,3,0);gfx_tri(155,29,1,3,0);W(92,54,"moving: longer path");
}

static void p03(void){
 /* 03 Minkowski light cone */
 card("03_minkowski","SPACETIME","light cone 45°","nothing beats c","worldline inside");
 for(int y=10;y<=58;y++){int h=y<34?34-y:y-34;for(int x=46-h;x<=46+h;x++)lit(x,y,.3);}
 ln(22,10,70,58,0);ln(70,10,22,58,0);dline(46,8,46,60,1);dline(6,34,86,34,1);
 {double qx=0,qy=0;for(int i=0;i<=48;i++){double y=58-i,x=46+4*sin((34-y)/4.5);if(i)ln(qx,qy,x,y,0);qx=x;qy=y;}}
 disc(46,34,2,0);gfx_fill(32,12,30,9,2);W(34,13,"future");gfx_fill(35,49,24,9,2);W(37,50,"past");gfx_fill(50,28,18,9,2);W(52,29,"now");
}

static void p04(void){
 /* 04 twin paradox */
 card("04_twins","TWIN PARADOX","v = 0.8c","Earth twin: 10 y","Traveler: 6 y");
 ln(22,58,22,8,0);ln(22,58,42,33,0);ln(42,33,22,8,0);
 for(int i=0;i<=10;i++)gfx_hline(17,21,58-5*i,0);
 for(int k=0;k<=3;k++){gfx_fill(22+(int)lround(20*k/3.0)-1,58-(int)lround(25*k/3.0)-1,3,3,0);}
 for(int k=1;k<=3;k++){gfx_fill(42-(int)lround(20*k/3.0)-1,33-(int)lround(25*k/3.0)-1,3,3,0);}
 W(24,2,"home");W(47,30,"away");W(28,54,"tick = 1 y");
}

static void p05(void){
 /* 05 GPS clocks */
 card("05_gps","GPS CLOCKS","gravity +45 µs/d","speed  -7 µs/d","net   +38 µs/d");
 ball(28,64,31,0,-.6,.8);arc(28,62,46,46,PI+.35,2*PI-.15,1);
 {double a=-1.08,sx=28+46*cos(a),sy=62+46*sin(a);gfx_fill(lround(sx)-2,lround(sy)-2,5,5,0);gfx_fill(lround(sx)-9,lround(sy)-1,6,3,0);gfx_fill(lround(sx)+4,lround(sy)-1,6,3,0);
  dline(sx,sy+3,22,36,1);clk(sx+14,lround(sy)+8,4,2,0,0);}
 clk(18,30,5,5,30,0);W(4,52,"ground");
}

static void p06(void){
 /* 06 gravity clock rate */
 frame("06_gravity_clock","CLOCK RATE","near a black hole",0,0,0);
 gfx_hline(14,184,52,2);gfx_vline(16,12,52,2);dline(16,14,184,14,1);
 {double qx=16,qy=52;for(int px_=16;px_<=180;px_++){double r=1+(px_-16)*7/164.0,f=sqrt(1-1/r),y=52-f*38;if(px_>16)ln(qx,qy,px_,y,2);qx=px_;qy=y;}
  disc(28,30,2,2);S(33,33,"1.5rs: 0.58");S(130,24,"far away: 1");S(20,44,"horizon: 0");S(4,10,"1");}
}

static void p07(void){
 /* 07 time loop */
 sky("07_time_loop",14);
 {double cx=52,rx=40,ry=9;gfx_vline(12,14,52,1);gfx_vline(92,14,52,1);ell(cx,14,rx,ry,1);arc(cx,52,rx,ry,0,PI,1);
  ell(cx,33,rx,ry,0);ell(cx,34,rx,ry,0);
  for(int i=0;i<10;i++){double th=i*2*PI/10+.3,Px=cx+rx*cos(th),Py=33+ry*sin(th),tx=-rx*sin(th),ty=ry*cos(th),tl=hypot(tx,ty);tx/=tl;ty/=tl;
   double ax=.85*tx,ay=-.55+.85*ty,al=hypot(ax,ay);ax/=al;ay/=al;int c=sin(th)>0?0:1;
   for(int s=-1;s<=1;s+=2){double a=s*.55,ex=ax*cos(a)-ay*sin(a),ey=ax*sin(a)+ay*cos(a);ln(Px,Py,Px+11*ex,Py+11*ey,c);}
   disc(lround(Px),lround(Py),1,c);}
  gfx_vline(4,14,50,0);gfx_tri(2,10,0,3,0);W(1,52,"t");}
 W(100,4,"TIME LOOP");W(100,18,"cones tip over:");W(100,32,"a circle in space");W(100,46,"= loop in time");
}

static void p08(void){
 /* 08 wormhole clocks */
 sky("08_wormhole",25);
 bez(18,21,38,32,66,32,86,21,0);bez(18,47,38,36,66,36,86,47,0);ell(18,34,5,13,0);ell(86,34,5,13,0);
 dline(18,34,86,34,1);disc(52,34,2,0);
 clk(18,10,6,12,12,0);clk(86,10,6,7,40,0);W(40,6,"Δt");dline(26,10,36,10,1);dline(62,10,78,10,1);
 W(108,4,"WORMHOLE");W(108,18,"one mouth moves");W(108,32,"clocks differ");W(108,46,"= time machine?");
}

static void p09(void){
 /* 09 block universe */
 sky("09_block_universe",18);
 {int yb[4]={54,42,30,18};const char*lb[4]={"t1","NOW","t3","t4"};double pxs[4],pys[4];
  for(int i=0;i<4;i++){for(int r=0;r<10;r++){int xl=8+r*16/9,xr=64+r*16/9;for(int x=xl;x<=xr;x++)lit(x,yb[i]-r,i==1?.55:.2);}
   ln(8,yb[i],64,yb[i],0);ln(64,yb[i],80,yb[i]-9,0);ln(80,yb[i]-9,24,yb[i]-9,0);ln(24,yb[i]-9,8,yb[i],0);
   pxs[i]=44+10*sin(i*1.7+.4);pys[i]=yb[i]-4.5;W(86,yb[i]-7,lb[i]);}
  ln(pxs[0]-3,60,pxs[0],pys[0],0);for(int i=0;i<3;i++)ln(pxs[i],pys[i],pxs[i+1],pys[i+1],0);ln(pxs[3],pys[3],pxs[3]+3,4,0);
  for(int i=0;i<4;i++)disc(lround(pxs[i]),lround(pys[i]),2,i==1?2:0),px(lround(pxs[i]),lround(pys[i]),0);}
 W(112,4,"BLOCK UNIVERSE");W(112,18,"one view says:");W(112,32,"all moments");W(112,46,"are real alike");
}

static void p10(void){
 /* 10 arrow of time */
 frame("10_arrow_of_time","ARROW OF TIME","entropy","low S","mixing","max S");
 {double sp[3]={.28,.62,1};sd=5;for(int p=0;p<3;p++){int x0=4+p*66;gfx_rect(x0,13,52,38,2);
   for(int k=0;k<34;k++)gfx_fill(x0+3+rn((int)(sp[p]*44)+1),16+rn(32),2,2,2);
   if(p==0)dline(x0+16,13,x0+16,51,1);if(p<2)gfx_tri(x0+57,29,3,3,2);}}
}

static void p11(void){
 /* 11 time crystal */
 frame("11_time_crystal","TIME CRYSTAL","period 2T",0,0,0);
 S(4,11,"drive");
 for(int i=0;i<6;i++)gfx_fill(6+i*14,20,4,7,2);gfx_hline(4,90,27,1);
 gfx_hline(6,20,31,1);gfx_vline(6,30,32,1);gfx_vline(20,30,32,1);S(10,33,"T");
 S(4,41,"spins");
 for(int i=0;i<6;i++){int y=(i%2)?60:50,x=6+i*14;gfx_hline(x,x+14,y,2);if(i<5){int y2=((i+1)%2)?60:50;gfx_vline(x+14,y<y2?y:y2,y<y2?y2:y,2);}}
 for(int j=0;j<5;j++)for(int i=0;i<8;i++){int x=100+i*11,y=14+j*10;gfx_rect(x,y,10,9,1);gfx_tri(x+2,y+3,(j%2)?1:0,3,2);}
}

static void p12(void){
 /* 12 delayed choice */
 sky("12_delayed_choice",18);
 disc(8,32,2,0);for(int k=1;k<=3;k++)arc(8,32,8+k*9,8+k*9,-.9,.9,1);
 gfx_vline(44,10,25,0);gfx_vline(45,10,25,0);gfx_vline(44,29,35,0);gfx_vline(45,29,35,0);gfx_vline(44,39,56,0);gfx_vline(45,39,56,0);
 for(int k=1;k<=4;k++){arc(44,27,k*12.0,k*12.0,-1.0,1.0,1);arc(44,37,k*12.0,k*12.0,-1.0,1.0,1);}
 gfx_vline(100,8,58,0);
 for(int y=10;y<=56;y++){double d=y-32,Iv=cos(PI*d/8)*cos(PI*d/8)/(1+d*d/320.0);gfx_hline(102,102+(int)lround(Iv*15),y,0);}
 W(120,4,"DELAYED CHOICE");W(120,18,"choose after");W(120,32,"photon passed");W(120,46,"no past signal");
}

static void p13(void){
 /* 13 universe timeline */
 frame("13_universe_timeline","UNIVERSE TIMELINE","log time",0,0,0);
 {double lg[6]={-43.3,-32,-5,2.26,13.08,17.64};const char*nm[6]={"Planck","inflation","protons","nuclei","atoms","now"},*ex[6]={"1e-43 s","1e-32 s","1e-5 s","3 min","380 ky","13.8 Gy"};
  double ppd=176/60.94;gfx_fill(8,32,177,3,2);
  for(int d=-40;d<=10;d+=10){int x=8+(int)lround((d+43.3)*ppd);gfx_vline(x,29,31,2);gfx_vline(x,36,38,2);}
  for(int i=0;i<6;i++){int x=8+(int)lround((lg[i]+43.3)*ppd),w=TW(s_,nm[i]),w2=TW(s_,ex[i]);gfx_fill(x-1,28,3,9,2);
   int y=(i%2==0)?12:40,tx=x-w/2,ex_=x-w2/2;if(i==3){tx-=10;ex_-=10;}if(i==0){tx=2;ex_=2;}if(i==5){tx=190-w;ex_=190-w2;}
   S(tx,y,nm[i]);S(ex_,y+9,ex[i]);}}
}

static void p14(void){
 /* 14 expansion */
 frame("14_expansion","EXPANSION","scale factor a",0,0,0);
 {double t0=0;for(double t=1;t<30;t+=.01)if(Ha(t)>=1){t0=t;break;}double am=Ha(30);char b[24];
  gfx_hline(14,184,52,2);gfx_vline(16,12,52,2);double qx=16,qy=52;
  for(int px_=16;px_<=180;px_++){double t=(px_-16)*30/164.0,y=52-Ha(t)/am*38;if(px_>16)ln(qx,qy,px_,y,2);qx=px_;qy=y;}
  int xn=16+(int)lround(t0*164/30),yn=52-(int)lround(38/am);dline(xn,12,xn,52,1);disc(xn,yn,2,2);
  sprintf(b,"now %.1f Gy",t0);S(xn-TW(s_,b)-4,yn-12,b);S(22,14,"slowing");S(120,30,"speeding up");S(150,54,"30 Gy");S(4,54,"0");}
}

static void p15(void){
 /* 15 gamma versus speed */
 frame("15_gamma_curve","TIME SLOWS","γ vs v/c",0,0,0);
 gfx_hline(12,184,52,2);gfx_vline(14,12,52,2);dline(182,12,182,52,1);
 {double qx=14,qy=52;for(int px_=14;px_<=181;px_++){double v=(px_-14)/168.0*.995,g=1/sqrt(1-v*v),y=52-(g-1)/9.0*40;if(px_>14)ln(qx,qy,px_,y,2);qx=px_;qy=y;}
  double vs[3]={.866,.99,.9};(void)vs;
  int x2=14+(int)lround(.866/.995*168),y2=52-(int)lround(1/9.0*40);disc(x2,y2,2,2);S(x2-34,y2-12,"v=.87c γ=2");
  int x7=14+(int)lround(.99/.995*168);disc(x7,52-(int)lround((1/sqrt(1-.9801)-1)/9.0*40),2,2);S(x7-62,16,"v=.99c γ=7");
  S(4,12,"γ");SR(180,44,"c");}
}

static void p16(void){
 /* 16 looking back in time */
 sky("16_lookback",15);W(3,2,"LOOKING BACK IN TIME");
 {double rr[4]={8,16,24,31},an[4]={-1.05,-.45,.25,.85};const char*nm[4]={"Sun 8 min","Sirius 8.6 y","Pleiades 440 y","Andromeda 2.5 My"};int ly[4]={8,22,36,50};
  disc(46,34,2,0);for(int i=0;i<4;i++){ell(46,34,rr[i],rr[i],1);double dx=46+rr[i]*cos(an[i]),dy=34+rr[i]*sin(an[i]);disc(lround(dx),lround(dy),1,0);dline(dx,dy,106,ly[i]+4,1);W(108,ly[i],nm[i]);}
  W(3,56,"far = long ago");}
}

static void p17(void){
 /* 17 branching histories */
 sky("17_branching",12);W(3,1,"BRANCHING HISTORIES");
 disc(8,32,2,0);br(8,32,0,1);W(3,56,"many worlds: each outcome splits");
}

static void p18(void){
 /* 18 simultaneity */
 sky("18_simultaneity",18);W(3,2,"SIMULTANEITY");W(100,2,"rider: front first");
 gfx_hline(0,191,50,0);gfx_rect(50,28,90,18,0);gfx_rect(56,31,10,7,1);gfx_rect(78,31,10,7,1);gfx_rect(100,31,10,7,1);gfx_rect(122,31,10,7,1);
 disc(62,48,2,0);disc(128,48,2,0);disc(95,40,1,0);ln(95,41,95,45,0);
 {int bx[2]={50,140};for(int k=0;k<2;k++){int x=bx[k];ln(x,12,x-4,18,0);ln(x-4,18,x+2,21,0);ln(x+2,21,x-2,25,0);ln(x-2,25,x,28,0);}}
 arc(50,28,45,45,-1.2,0,1);arc(140,28,45,45,PI,PI+1.2,1);arc(50,28,30,30,-1.0,0,1);arc(140,28,30,30,PI,PI+1.0,1);
 W(150,34,"v →");W(3,53,"platform: both flashes together");
}

static void (*const PIC[])(void) = {p01,p02,p03,p04,p05,p06,p07,p08,p09,p10,p11,p12,p13,p14,p15,p16,p17,p18};

void th_art_time(int i){ th_begin(i); PIC[i](); }
