/* Shared drawing helpers for the Theories pictures (th_*.c). Screen is 192x64, colours 0 clear / 1 light / 2 dark.
   Included by each picture file, so everything here is static. */
#ifndef TH_LIB_H
#define TH_LIB_H
#include "core.h"
#include "theories.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <complex.h>
#define F (&jy_fontM)
#define s_ (&jy_fontS)
static const char*cur="";
static const struct{const char*u;unsigned char r[9];}G[]={
 {"Ω",{0x0E,0x11,0x11,0x11,0x11,0x0A,0x0A,0x1B,0}},
 {"µ",{0,0,0x12,0x12,0x12,0x12,0x1D,0x10,0x10}},
 {"τ",{0,0,0x1F,0x04,0x04,0x04,0x05,0x02,0}},
 {"χ",{0,0,0x11,0x0A,0x04,0x04,0x0A,0x11,0}},
 {"∇",{0x1F,0x11,0x11,0x0A,0x0A,0x04,0x04,0,0}},
 {"Δ",{0,0x04,0x04,0x0A,0x0A,0x11,0x11,0x1F,0}},
 {"θ",{0x0E,0x11,0x11,0x1F,0x11,0x11,0x0E,0,0}},
 {"Λ",{0x04,0x04,0x0A,0x0A,0x11,0x11,0x11,0,0}},
 {"↔",{0,0,0,0x0A,0x1F,0x0A,0,0,0}},
 {"↑",{0x04,0x0E,0x15,0x04,0x04,0x04,0x04,0,0}},
 {"↓",{0x04,0x04,0x04,0x04,0x15,0x0E,0x04,0,0}},
 {"ħ",{0x08,0x1C,0x08,0x0E,0x09,0x09,0x09,0,0}}};
#define NG 12
static int TC=2;
static int glyph(const char*s){for(int i=0;i<NG;i++)if(!strncmp(s,G[i].u,strlen(G[i].u)))return i;return -1;}
/* draws or measures a string, using the bitmaps above for symbols the font lacks */
static int run(const jy_font*f,int x,int y,const char*s,int draw){int x0=x;char b[96];int n=0;
 for(;;){int g=*s?glyph(s):-1;if(!*s||g>=0){b[n]=0;if(n){if(draw)gfx_text(f,x,y,b,TC);x+=gfx_text_w(f,b);n=0;}
   if(!*s)break;if(draw)for(int r=0;r<9;r++)for(int c=0;c<5;c++)if(G[g].r[r]&(16>>c))gfx_px(x+c,y+(f==F?1:-1)+r,TC);x+=6;s+=strlen(G[g].u);}
  else b[n++]=*s++;}
 return x-x0;}
static int TW(const jy_font*f,const char*s){return run(f,0,0,s,0);}
static void chk(int x,const jy_font*f,const char*s){if(x<0||x+TW(f,s)>192){th_overflow++;if(getenv("THDBG"))printf("OVF x=%d w=%d \"%s\" in %s\n",x,TW(f,s),s,cur);}}   /* counted, checked by tests/test_theories.c */
static void T(int x,int y,const char*s){chk(x,F,s);run(F,x,y,s,1);}
static void S(int x,int y,const char*s){chk(x,s_,s);run(s_,x,y,s,1);}
static void TR(int x,int y,const char*s){T(x-TW(F,s),y,s);}
static void SR(int x,int y,const char*s){S(x-TW(s_,s),y,s);}
/* standard frame: inverted title bar 0..8, content 10..54, key bar 56..63 */
static void frame(const char*n,const char*title,const char*tag,const char*k1,const char*k2,const char*k3){
 cur=n;gfx_clear();S(2,1,title);if(tag)SR(190,1,tag);gfx_invert(0,0,192,9);
 const char*k[3]={k1,k2,k3};if(k1||k2||k3){gfx_hline(0,191,55,1);for(int i=0;i<3;i++)if(k[i])S(i*64+(64-TW(s_,k[i]))/2,57,k[i]);gfx_vline(63,56,63,1);gfx_vline(127,56,63,1);}}
static void save(void){}   /* pictures are drawn on demand, nothing to keep */
/* label left, value right */
static void kv(int row,const char*l,const char*v){int y=11+row*14;T(3,y,l);TR(188,y,v);}
static void sel(int row){gfx_invert(0,10+row*14,192,14);}
/* input above, answer large at bottom right */
static void io(const char*in,const char*out){T(3,12,in);gfx_hline(3,188,28,1);TR(188,38,out);}
static void brk(int x,int y,int w,int h){gfx_vline(x,y,y+h,2);gfx_hline(x,x+2,y,2);gfx_hline(x,x+2,y+h,2);gfx_vline(x+w,y,y+h,2);gfx_hline(x+w-2,x+w,y,2);gfx_hline(x+w-2,x+w,y+h,2);}
static void mat(int x,int y,int r,int c,const char**v,int cw){brk(x,y,c*cw+4,r*11);for(int i=0;i<r;i++)for(int j=0;j<c;j++){const char*s=v[i*c+j];S(x+2+j*cw+(cw-TW(s_,s))/2,y+2+i*11,s);}}
static void bar(int y,int pct){gfx_rect(3,y,186,7,2);gfx_fill(5,y+2,182*pct/100,3,2);}
static double par(double x){return x*x-4*x+1;}static double lin(double x){return x-1;}
#define OX 46
#define OY 33
static void curve(double(*f)(double)){int px=0,py=0;for(int i=0;i<192;i++){int y=OY-(int)lround(f((i-OX)/28.0)*6);if(i)gfx_line(px,py,i,y,2);px=i;py=y;}}
static void graph(const char*n,const char*tag,double x,const char*a,const char*b,int two){
 frame(n,"GRAPH",tag,0,0,0);gfx_clip(0,9,191,53);gfx_hline(0,191,OY,1);gfx_vline(OX,9,53,1);
 for(int i=-1;i<=5;i++){int X=OX+i*28;gfx_vline(X,OY-1,OY+1,2);}
 curve(par);if(two)curve(lin);int X=OX+(int)lround(x*28),Y=OY-(int)lround((two==2?lin(x):par(x))*6);
 gfx_vline(X,Y-4,Y+4,2);gfx_hline(X-4,X+4,Y,2);gfx_noclip();gfx_hline(0,191,55,2);S(3,57,a);SR(189,57,b);save();}
static const int BY[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
static unsigned sd=9;static int rn(int n){sd=sd*1103515245+12345;return (sd>>16)%n;}
static void dot(double x,double y,int c){if(x>=0&&x<192&&y>=0&&y<64)gfx_px(lround(x),lround(y),c);}
static void sky(const char*n,int stars){cur=n;gfx_clear();gfx_fill(0,0,192,64,2);for(int i=0;i<stars;i++)dot(rn(192),rn(64),0);}
static void W(int x,int y,const char*s){chk(x,s_,s);TC=0;run(s_,x,y,s,1);TC=2;}
static void Wm(int x,int y,const char*s){chk(x,F,s);TC=0;run(F,x,y,s,1);TC=2;}
static void lit(int x,int y,double v){if(x<0||x>191||y<0||y>63)return;gfx_px(x,y,v*16>BY[(y&3)*4+(x&3)]+.5?0:2);}
/* shaded ball; tex: 0 rock, 1 bands, 2 craters, 3 sun */
static void ball(int cx,int cy,int r,int tex,double lx,double lz){for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++){double nx=(double)x/r,ny=(double)y/r,q=1-nx*nx-ny*ny;if(q<0)continue;double nz=sqrt(q),v=nx*lx-ny*.3+nz*lz;if(v<0)v=0;
 if(tex==1)v*=.72+.28*sin(ny*17+sin(nx*5));if(tex==2){double k=sin(nx*11)*sin(ny*9)+sin((nx+ny)*7);if(k>.9)v*=.45;}if(tex==3)v=.75+.25*nz-(rn(7)==0?.3:0);lit(cx+x,cy+y,v+.04);}}
static void ring(int cx,int cy,double a,double b,int front){for(int i=0;i<900;i++){double t=i*6.28319/900,s=sin(t);if((s>0)!=front)continue;dot(cx+a*cos(t),cy+b*s,0);}}
static void branch(double x,double y,double z,double az,double el,double len,int n){double x2=x+len*cos(el)*cos(az),y2=y+len*cos(el)*sin(az),z2=z+len*sin(el);
 gfx_line(lround(96+(x*.87-y*.5)),lround(62-z-(x*.5+y*.87)*.3),lround(96+(x2*.87-y2*.5)),lround(62-z2-(x2*.5+y2*.87)*.3),2);
 if(n)for(int i=0;i<3;i++)branch(x2,y2,z2,az+i*2.094+.6,i?el-.75:el-.2,len*.74,n-1);}
static void spiral(int cx,int cy,double R,double flat,double rot,int n){for(int i=0;i<n;i++){double r=rn(1000)/1000.0,t=(i&1)*3.14159+r*8+(rn(100)-50)/90.0,x=r*R*cos(t),y=r*R*flat*sin(t);dot(cx+x*cos(rot)-y*sin(rot),cy+x*sin(rot)+y*cos(rot),0);}}
static void cloud(int cx,int cy,double rx,double ry,int n){for(int i=0;i<n;i++){double r=sqrt(rn(1000)/1000.0)*(rn(1000)/1000.0+.3),t=rn(628)/100.0;dot(cx+rx*r*cos(t)+rn(5)-2,cy+ry*r*sin(t),0);}}
static void star(int x,int y,int s){gfx_hline(x-s,x+s,y,0);gfx_vline(x,y-s,y+s,0);gfx_fill(x-1,y-1,3,3,0);}
static void card(const char*n,const char*t,const char*a,const char*b,const char*c){sky(n,30);W(92,4,t);W(92,21,a);W(92,35,b);W(92,49,c);}

/* ---- helpers added for the string theory and time sets ---- */
#define PI 3.14159265358979
static void px(int x,int y,int c){if(x>=0&&x<192&&y>=0&&y<64)gfx_px(x,y,c);}
static void ln(double x0,double y0,double x1,double y1,int c){gfx_line(lround(x0),lround(y0),lround(x1),lround(y1),c);}
static void arc(double cx,double cy,double rx,double ry,double a0,double a1,int c){double m=rx>ry?rx:ry;int n=(int)(fabs(a1-a0)*m*.8)+6;double qx=0,qy=0;for(int i=0;i<=n;i++){double a=a0+(a1-a0)*i/n,x=cx+rx*cos(a),y=cy+ry*sin(a);if(i)ln(qx,qy,x,y,c);qx=x;qy=y;}}
static void ell(double cx,double cy,double rx,double ry,int c){arc(cx,cy,rx,ry,0,2*PI,c);}
static void disc(int cx,int cy,int r,int c){for(int y=-r;y<=r;y++){int h=(int)floor(sqrt((double)r*r-y*y)+.5);gfx_hline(cx-h,cx+h,cy+y,c);}}
static void dline(double x0,double y0,double x1,double y1,int c){double L=hypot(x1-x0,y1-y0);int n=(int)L;for(int i=0;i<=n;i++)if((i/3)%2==0){double u=L>0?i/L:0;px(lround(x0+(x1-x0)*u),lround(y0+(y1-y0)*u),c);}}
/* closed loop with n wiggles around radius R */
static void wig(double cx,double cy,double R,int n,double amp,double ph,int c){int N=(int)(R*10)+30;double qx=0,qy=0;for(int i=0;i<=N;i++){double t=2*PI*i/N,r=R+amp*sin(n*t+ph),x=cx+r*cos(t),y=cy+r*sin(t);if(i)ln(qx,qy,x,y,c);qx=x;qy=y;}}
static void bez(double x0,double y0,double x1,double y1,double x2,double y2,double x3,double y3,int c){double qx=x0,qy=y0;for(int i=1;i<=24;i++){double t=i/24.0,u=1-t,x=u*u*u*x0+3*u*u*t*x1+3*u*t*t*x2+t*t*t*x3,y=u*u*u*y0+3*u*u*t*y1+3*u*t*t*y2+t*t*t*y3;ln(qx,qy,x,y,c);qx=x;qy=y;}}
/* rotated ellipse */
static void rell(double cx,double cy,double rx,double ry,double rot,int c){double qx=0,qy=0;for(int i=0;i<=48;i++){double t=2*PI*i/48,x=rx*cos(t),y=ry*sin(t),X=cx+x*cos(rot)-y*sin(rot),Y=cy+x*sin(rot)+y*cos(rot);if(i)ln(qx,qy,X,Y,c);qx=X;qy=Y;}}
static void clk(int cx,int cy,int r,double hour,double min,int c){ell(cx,cy,r,r,c);double ah=hour/12*2*PI,am=min/60*2*PI;ln(cx,cy,cx+r*.55*sin(ah),cy-r*.55*cos(ah),c);ln(cx,cy,cx+r*.85*sin(am),cy-r*.85*cos(am),c);px(cx,cy,c);}

static void arrow(double x0,double y0,double x1,double y1,int c){ln(x0,y0,x1,y1,c);double a=atan2(y1-y0,x1-x0);ln(x1,y1,x1-5*cos(a-.45),y1-5*sin(a-.45),c);ln(x1,y1,x1-5*cos(a+.45),y1-5*sin(a+.45),c);}
/* start of one picture: clean screen, no clip, fixed random seed so a picture looks the same every time */
static void th_begin(int i){gfx_clear();gfx_noclip();TC=2;cur="";sd=9+31u*i;}

#endif
