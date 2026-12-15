#include "core.h"
#include "scenes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define F (&jy_fontM)
#define s_ (&jy_fontS)
static const char*cur="";
static const struct{const char*u;unsigned char r[9];}G[]={
 {"Ω",{0x0E,0x11,0x11,0x11,0x11,0x0A,0x0A,0x1B,0}},
 {"µ",{0,0,0x12,0x12,0x12,0x12,0x1D,0x10,0x10}},
 {"τ",{0,0,0x1F,0x04,0x04,0x04,0x05,0x02,0}},
 {"χ",{0,0,0x11,0x0A,0x04,0x04,0x0A,0x11,0}},
 {"∇",{0x1F,0x11,0x11,0x0A,0x0A,0x04,0x04,0,0}}};
static int glyph(const char*s){for(int i=0;i<5;i++)if(!strncmp(s,G[i].u,strlen(G[i].u)))return i;return -1;}
/* draws or measures a string, using the bitmaps above for symbols the font lacks */
static int run(const jy_font*f,int x,int y,const char*s,int draw){int x0=x;char b[96];int n=0;
 for(;;){int g=*s?glyph(s):-1;if(!*s||g>=0){b[n]=0;if(n){if(draw)gfx_text(f,x,y,b,2);x+=gfx_text_w(f,b);n=0;}
   if(!*s)break;if(draw)for(int r=0;r<9;r++)for(int c=0;c<5;c++)if(G[g].r[r]&(16>>c))gfx_px(x+c,y+(f==F?1:-1)+r,2);x+=6;s+=strlen(G[g].u);}
  else b[n++]=*s++;}
 return x-x0;}
static int TW(const jy_font*f,const char*s){return run(f,0,0,s,0);}
static void chk(int x,const jy_font*f,const char*s){if(x<0||x+TW(f,s)>192)fprintf(stderr,"overflow %s: %s\n",cur,s);}
static void T(int x,int y,const char*s){chk(x,F,s);run(F,x,y,s,1);}
static void S(int x,int y,const char*s){chk(x,s_,s);run(s_,x,y,s,1);}
static void TR(int x,int y,const char*s){T(x-TW(F,s),y,s);}
static void SR(int x,int y,const char*s){S(x-TW(s_,s),y,s);}
/* standard frame: inverted title bar 0..8, content 10..54, key bar 56..63 */
static void frame(const char*n,const char*title,const char*tag,const char*k1,const char*k2,const char*k3){
 cur=n;gfx_clear();S(2,1,title);if(tag)SR(190,1,tag);gfx_invert(0,0,192,9);
 const char*k[3]={k1,k2,k3};if(k1||k2||k3){gfx_hline(0,191,55,1);for(int i=0;i<3;i++)if(k[i])S(i*64+(64-TW(s_,k[i]))/2,57,k[i]);gfx_vline(63,56,63,1);gfx_vline(127,56,63,1);}}

/* label left, value right */
static void kv(int row,const char*l,const char*v){int y=11+row*14;T(3,y,l);TR(188,y,v);}
static void sel(int row){gfx_invert(0,10+row*14,192,14);}
/* input above, answer large at bottom right */
static void io(const char*in,const char*out){T(3,12,in);gfx_hline(3,188,28,1);TR(188,38,out);}
static void brk(int x,int y,int w,int h){gfx_vline(x,y,y+h,2);gfx_hline(x,x+2,y,2);gfx_hline(x,x+2,y+h,2);gfx_vline(x+w,y,y+h,2);gfx_hline(x+w-2,x+w,y,2);gfx_hline(x+w-2,x+w,y+h,2);}
static void mat(int x,int y,int r,int c,const char**v,int cw){brk(x,y,c*cw+4,r*11);for(int i=0;i<r;i++)for(int j=0;j<c;j++){const char*s=v[i*c+j];S(x+2+j*cw+(cw-TW(s_,s))/2,y+2+i*11,s);}}
static void bar(int y,int pct){gfx_rect(3,y,186,7,2);gfx_fill(5,y+2,182*pct/100,3,2);}

static void save(void) {}

static double par(double x){return x*x-4*x+1;}
static double lin(double x){return x-1;}

#define OX 46
#define OY 33
static void curve(double(*f)(double)){int px=0,py=0;for(int i=0;i<192;i++){int y=OY-(int)lround(f((i-OX)/28.0)*6);if(i)gfx_line(px,py,i,y,2);px=i;py=y;}}

static unsigned s=12345;
static int rnd(int n){s=s*1103515245+12345;return (s>>16)%n;}

static void begin(const char*n){cur=n;gfx_clear();}

static void P(double x,double y){if(x>=0&&x<192&&y>=0&&y<64)gfx_px((int)x,(int)y,2);}

static void C(int x,int y,const char*t){S(x-TW(s_,t)/2,y,t);}

static void L(double a,double b,double c,double d){gfx_line(lround(a),lround(b),lround(c),lround(d),2);}

static void koch(double x0,double y0,double x1,double y1,int n){if(!n){L(x0,y0,x1,y1);return;}double dx=(x1-x0)/3,dy=(y1-y0)/3,ax=x0+dx,ay=y0+dy,bx=x0+2*dx,by=y0+2*dy,px=ax+dx/2+dy*0.866,py=ay+dy/2-dx*0.866;koch(x0,y0,ax,ay,n-1);koch(ax,ay,px,py,n-1);koch(px,py,bx,by,n-1);koch(bx,by,x1,y1,n-1);}

static void tree(double ax,double ay,double bx,double by,int n){double dx=bx-ax,dy=by-ay,cx=bx+dy,cy=by-dx,ex=ax+dy,ey=ay-dx,mx=ex+(dx+dy)/2,my=ey+(dy-dx)/2;L(ax,ay,bx,by);L(bx,by,cx,cy);L(cx,cy,ex,ey);L(ex,ey,ax,ay);if(n){tree(ex,ey,mx,my,n-1);tree(mx,my,cx,cy,n-1);}}

static const int BY[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5}
;

static unsigned sd=9;
static int rn(int n){sd=sd*1103515245+12345;return (sd>>16)%n;}

static void dot(double x,double y,int c){if(x>=0&&x<192&&y>=0&&y<64)gfx_px(lround(x),lround(y),c);}

static void sky(const char*n,int stars){cur=n;gfx_clear();gfx_fill(0,0,192,64,2);for(int i=0;i<stars;i++)dot(rn(192),rn(64),0);}

static void W(int x,int y,const char*s){gfx_text(s_,x,y,s,0);}

static void lit(int x,int y,double v){if(x<0||x>191||y<0||y>63)return;gfx_px(x,y,v*16>BY[(y&3)*4+(x&3)]+.5?0:2);}

/* shaded ball;
 tex: 0 rock, 1 bands, 2 craters, 3 sun */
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
static void SC_0(int var) { char t[40]; (void)t; (void)var; 
 {begin("01_life");static char a[64][192],b[64][192];for(int y=0;y<64;y++)for(int x=0;x<192;x++)a[y][x]=rnd(3)==0;
  for(int g=0;g<60;g++){for(int y=0;y<64;y++)for(int x=0;x<192;x++){int c=0;for(int i=-1;i<2;i++)for(int j=-1;j<2;j++)if(i||j)c+=a[(y+i+64)%64][(x+j+192)%192];b[y][x]=c==3||(a[y][x]&&c==2);}memcpy(a,b,sizeof a);}
  for(int y=0;y<64;y++)for(int x=0;x<192;x++)if(a[y][x])P(x,y);} }
static void SC_1(int var) { char t[40]; (void)t; (void)var; 
 {begin("02_rule30");char a[192]={0},b[192];a[96]=1;for(int y=0;y<64;y++){for(int x=0;x<192;x++)if(a[x])P(x,y);for(int x=0;x<192;x++){int v=a[(x+191)%192]*4+a[x]*2+a[(x+1)%192];b[x]=(30>>v)&1;}memcpy(a,b,192);}} }
static void SC_2(int var) { char t[40]; (void)t; (void)var; 
 for(int j=var;j<var+1;j++){begin(j?"04_julia":"03_mandelbrot");for(int y=0;y<64;y++)for(int x=0;x<192;x++){double u=j?(x-96)/48.0:(x-128)/48.0,v=(y-32)/(j?40.0:28.0),a=j?u:0,b=j?v:0,cr=j?-0.8:u,ci=j?0.156:v;int i=0;for(;i<60&&a*a+b*b<4;i++){double t=a*a-b*b+cr;b=2*a*b+ci;a=t;}if(i==60||(i>4&&i&1))P(x,y);}} }
static void SC_3(int var) { char t[40]; (void)t; (void)var; 
 for(int j=var;j<var+1;j++){begin(j?"04_julia":"03_mandelbrot");for(int y=0;y<64;y++)for(int x=0;x<192;x++){double u=j?(x-96)/48.0:(x-128)/48.0,v=(y-32)/(j?40.0:28.0),a=j?u:0,b=j?v:0,cr=j?-0.8:u,ci=j?0.156:v;int i=0;for(;i<60&&a*a+b*b<4;i++){double t=a*a-b*b+cr;b=2*a*b+ci;a=t;}if(i==60||(i>4&&i&1))P(x,y);}} }
static void SC_4(int var) { char t[40]; (void)t; (void)var; 
 {begin("05_sierpinski");for(int y=0;y<64;y++)for(int x=0;x<=y;x++)if(!(x&(y-x)))P(96-y+2*x,y);} }
static void SC_5(int var) { char t[40]; (void)t; (void)var; 
 {begin("06_ant");static char g[64][192];int x=96,y=32,d=0;for(int i=0;i<11000;i++){d=(d+(g[y][x]?3:1))%4;g[y][x]^=1;x=(x+(d==1)-(d==3)+192)%192;y=(y+(d==2)-(d==0)+64)%64;}for(int j=0;j<64;j++)for(int i=0;i<192;i++)if(g[j][i])P(i,j);} }
static void SC_6(int var) { char t[40]; (void)t; (void)var; 
 {begin("07_lorenz");double x=1,y=1,z=1;for(int i=0;i<9000;i++){double dt=.004,dx=10*(y-x),dy=x*(28-z)-y,dz=x*y-8.0/3*z;x+=dx*dt;y+=dy*dt;z+=dz*dt;P(96+x*3.6,63-z*1.25);}} }
static void SC_7(int var) { char t[40]; (void)t; (void)var; 
 {begin("08_fern");double x=0,y=0;for(int i=0;i<12000;i++){int r=rnd(100);double nx,ny;if(r<1){nx=0;ny=.16*y;}else if(r<86){nx=.85*x+.04*y;ny=-.04*x+.85*y+1.6;}else if(r<93){nx=.2*x-.26*y;ny=.23*x+.22*y+1.6;}else{nx=-.15*x+.28*y;ny=.26*x+.24*y+.44;}x=nx;y=ny;P(10+y*17,32+x*11);}} }
static void SC_8(int var) { char t[40]; (void)t; (void)var; 
 {begin("09_ulam");int x=96,y=32,dx=1,dy=0,len=1,step=0,turn=0;for(int n=1;n<20000;n++){int pr=n>1;for(int k=2;k*k<=n;k++)if(n%k==0){pr=0;break;}if(pr)P(x,y);x+=dx;y+=dy;if(++step==len){step=0;int t=dx;dx=dy;dy=-t;if(++turn%2==0)len++;}}} }
static void SC_9(int var) { char t[40]; (void)t; (void)var; 
 {begin("10_sandpile");static int g[64][192];g[32][96]=2500;int more=1;while(more){more=0;for(int y=1;y<63;y++)for(int x=1;x<191;x++)if(g[y][x]>=4){int q=g[y][x]/4;g[y][x]%=4;g[y-1][x]+=q;g[y+1][x]+=q;g[y][x-1]+=q;g[y][x+1]+=q;more=1;}}for(int y=0;y<64;y++)for(int x=0;x<192;x++)if(g[y][x]==3||g[y][x]==1)P(x,y);} }
static void SC_10(int var) { char t[40]; (void)t; (void)var; 
 {begin("11_maze_gen");static char v[10][31];int st[400],n=0;st[n++]=0;v[0][0]=1;gfx_rect(3,2,187,61,2);for(int y=0;y<10;y++)for(int x=0;x<31;x++)gfx_rect(3+x*6,2+y*6,7,7,2);
  while(n){int c=st[n-1],x=c%31,y=c/31,o[4],m=0;if(x&&!v[y][x-1])o[m++]=c-1;if(x<30&&!v[y][x+1])o[m++]=c+1;if(y&&!v[y-1][x])o[m++]=c-31;if(y<9&&!v[y+1][x])o[m++]=c+31;if(!m){n--;continue;}int t=o[rnd(m)],tx=t%31,ty=t/31;v[ty][tx]=1;
   if(ty==y)gfx_fill(3+(tx>x?tx:x)*6,3+y*6,1,5,0);else gfx_fill(4+x*6,2+(ty>y?ty:y)*6,5,1,0);st[n++]=t;}} }
static void SC_11(int var) { char t[40]; (void)t; (void)var; 
 {begin("12_donut");static double zb[64][192];double A=1,B=.5;for(double t=0;t<6.28;t+=.07)for(double p=0;p<6.28;p+=.02){double c=cos(p),sn=sin(p),ct=cos(t),stt=sin(t),h=ct+2,D=1/(sn*h*sin(A)+stt*cos(A)+5),m=sn*h*cos(A)-stt*sin(A);int x=96+70*D*(c*h*cos(B)-m*sin(B)),y=32+70*D*(c*h*sin(B)+m*cos(B));
   double L=c*ct*sin(B)-cos(A)*ct*sn-sin(A)*stt+cos(B)*(cos(A)*stt-ct*sin(A)*sn);if(x>=0&&x<192&&y>=0&&y<64&&D>zb[y][x]){zb[y][x]=D;int bay[4]={0,2,3,1};gfx_px(x,y,(L+1.0)/2.4*4<bay[(x&1)+2*(y&1)]+.5?2:0);}}} }
static void SC_12(int var) { char t[40]; (void)t; (void)var; 
 {begin("13_dragon");static int X[4097],Y[4097];int d=0,a0=0,a1=0,b0=0,b1=0;for(int i=1;i<=1024;i++){X[i]=X[i-1]+(d==0)-(d==2);Y[i]=Y[i-1]+(d==1)-(d==3);if(X[i]<a0)a0=X[i];if(X[i]>a1)a1=X[i];if(Y[i]<b0)b0=Y[i];if(Y[i]>b1)b1=Y[i];d=(d+((((i&-i)<<1)&i)?3:1))%4;}
  double k=fmin(188.0/(a1-a0),60.0/(b1-b0));for(int i=1;i<=1024;i++)gfx_line(96+(X[i-1]-(a0+a1)/2.0)*k,32+(Y[i-1]-(b0+b1)/2.0)*k,96+(X[i]-(a0+a1)/2.0)*k,32+(Y[i]-(b0+b1)/2.0)*k,2);} }
static void SC_13(int var) { char t[40]; (void)t; (void)var; 
 {begin("14_lissajous");double px=0,py=0;for(int i=0;i<=1500;i++){double t=i*6.28319/1500,x=96+90*sin(3*t+1.57),y=32+30*sin(4*t);if(i)gfx_line(px,py,x,y,2);px=x;py=y;}} }
static void SC_14(int var) { char t[40]; (void)t; (void)var; 
 {begin("01_pascal_triangle");long r[7]={1};for(int n=0;n<6;n++){for(int k=0;k<=n;k++){sprintf(t,"%ld",r[k]);C(96+(2*k-n)*11,2+n*10,t);}for(int k=n+1;k>0;k--)r[k]+=r[k-1];}} }
static void SC_15(int var) { char t[40]; (void)t; (void)var; 
 {frame("02_pascal_pyramid","PASCAL PYRAMID","LAYER 4","< LAYER",0,"LAYER >");int f[5]={1,1,2,6,24};for(int i=0;i<=4;i++)for(int j=0;j<=i;j++){sprintf(t,"%d",f[4]/(f[4-i]*f[i-j]*f[j]));C(96+(2*j-i)*13,11+i*9,t);}} }
static void SC_16(int var) { char t[40]; (void)t; (void)var; 
 {frame("03_euclid_gcd","EUCLID","GCD 21",0,"STEP",0);kv(0,"1071 = 2×462","+147");kv(1,"462 = 3×147","+21");kv(2,"147 = 7×21","+0");} }
static void SC_17(int var) { char t[40]; (void)t; (void)var; 
 {begin("04_euclid_tiles");int w=1071,h=462,x=0,y=0;double k=0.13;while(w&&h){int q=w<h?w:h;gfx_rect(26+x*k,2+y*k,(int)(q*k)+1,(int)(q*k)+1,2);if(w>h){x+=q;w-=q;}else{y+=q;h-=q;}}} }
static void SC_18(int var) { char t[40]; (void)t; (void)var; 
 {begin("05_euclid_triangle");double r=23,x0=84,x1=107,y=39;for(int i=0;i<200;i++){double a=i*6.28319/200;gfx_px(lround(x0+r*cos(a)),lround(y+r*sin(a)*0.99),2);gfx_px(lround(x1+r*cos(a)),lround(y+r*sin(a)*0.99),2);}L(x0,y,x1,y);L(x0,y,95.5,y-19.9);L(x1,y,95.5,y-19.9);S(140,4,"Prop. I.1");} }
static void SC_19(int var) { char t[40]; (void)t; (void)var; 
 for(int k=var;k<var+1;k++){begin(k?"07_tesseract_turned":"06_tesseract");double a=k?1.1:0.4;int X[16],Y[16];for(int i=0;i<16;i++){double x=i&1?1:-1,y=i&2?1:-1,z=i&4?1:-1,w=i&8?1:-1,u=x*cos(a)-w*sin(a),v=x*sin(a)+w*cos(a),p=u*cos(.6)-z*sin(.6),q=u*sin(.6)+z*cos(.6),d=3/(3.2-v);X[i]=96+lround(p*d*24);Y[i]=32+lround((y*cos(.35)+q*sin(.35))*d*14);}
  for(int i=0;i<16;i++)for(int b=1;b<16;b*=2)if(!(i&b))gfx_line(X[i],Y[i],X[i|b],Y[i|b],2);} }
static void SC_20(int var) { char t[40]; (void)t; (void)var; 
 for(int k=var;k<var+1;k++){begin(k?"07_tesseract_turned":"06_tesseract");double a=k?1.1:0.4;int X[16],Y[16];for(int i=0;i<16;i++){double x=i&1?1:-1,y=i&2?1:-1,z=i&4?1:-1,w=i&8?1:-1,u=x*cos(a)-w*sin(a),v=x*sin(a)+w*cos(a),p=u*cos(.6)-z*sin(.6),q=u*sin(.6)+z*cos(.6),d=3/(3.2-v);X[i]=96+lround(p*d*24);Y[i]=32+lround((y*cos(.35)+q*sin(.35))*d*14);}
  for(int i=0;i<16;i++)for(int b=1;b<16;b*=2)if(!(i&b))gfx_line(X[i],Y[i],X[i|b],Y[i|b],2);} }
static void SC_21(int var) { char t[40]; (void)t; (void)var; 
 {begin("08_hyperbola");gfx_hline(0,191,32,2);gfx_vline(96,0,63,2);for(int s=-1;s<2;s+=2){double px=0,py=0;for(int i=-30;i<=30;i++){double u=i/15.0,x=96+s*18*cosh(u),y=32-9*sinh(u);if(i>-30)L(px,py,x,y);px=x;py=y;}}for(int x=-60;x<61;x+=4){gfx_px(96+x,32-x/2,2);gfx_px(96+x,32+x/2,2);}S(3,2,"x²-y²=1");} }
static void SC_22(int var) { char t[40]; (void)t; (void)var; 
 {begin("09_golden_spiral");double x=44,y=2,w=97,h=60;for(int i=0;i<8;i++){double q=w<h?w:h,cx,cy,a;int d=i%4;double sx=x,sy=y;if(d==0){cx=x+q;cy=y+q;a=3.14159;x+=q;w-=q;}else if(d==1){cx=x;cy=y+q;a=4.71239;y+=q;h-=q;}else if(d==2){sx=x+w-q;cx=sx;cy=y;a=0;w-=q;}else{sy=y+h-q;cx=x+q;cy=sy;a=1.5708;h-=q;}
   gfx_rect(lround(sx),lround(sy),lround(q)+1,lround(q)+1,2);for(int j=1;j<=30;j++){double p=a+(j-1)*1.5708/30,n=a+j*1.5708/30;L(cx+q*cos(p),cy+q*sin(p),cx+q*cos(n),cy+q*sin(n));}}S(146,2,"φ=1.618");} }
static void SC_23(int var) { char t[40]; (void)t; (void)var; 
 {begin("10_sunflower");for(int i=1;i<260;i++){double r=1.9*sqrt(i),a=i*2.399963;gfx_px(96+lround(r*cos(a)),32+lround(r*sin(a)),2);}} }
static void SC_24(int var) { char t[40]; (void)t; (void)var; 
 {frame("11_fibonacci","FIBONACCI, φ",0,0,"NEXT",0);kv(0,"F(10)/F(9) = 55/34","1.617647");kv(1,"F(15)/F(14)","1.618037");kv(2,"φ = (1+√5)/2","1.618034");} }
static void SC_25(int var) { char t[40]; (void)t; (void)var; 
 {begin("12_koch");koch(62,46,130,46,0);gfx_clear();koch(66,17,126,17,3);koch(126,17,96,62,3);koch(96,62,66,17,3);} }
static void SC_26(int var) { char t[40]; (void)t; (void)var; 
 {begin("13_pythagoras_tree");tree(84,62,108,62,0);gfx_clear();tree(89,63,103,63,6);} }
static void SC_27(int var) { char t[40]; (void)t; (void)var; 
 {begin("14_collatz");int n=27,i=0;double px=0,py=63;while(n>1){n=n&1?3*n+1:n/2;i++;double x=i*1.7,y=63-n*62.0/9232;L(px,py,x,y);px=x;py=y;}S(3,2,"Collatz 27: 111 steps");} }
static void SC_28(int var) { char t[40]; (void)t; (void)var; 
 {begin("15_mobius");for(int i=0;i<64;i++){double u=i*6.28319/64,px=0,py=0;for(int j=var;j<var+1;j++){double v=j?.4:-.4,r=1+v*cos(u/2),x=r*cos(u),y=r*sin(u),z=v*sin(u/2),X=96+x*55,Y=32+y*18-z*30;if(j&&i%3==0)L(px,py,X,Y);gfx_px(lround(X),lround(Y),2);px=X;py=Y;}}
   for(int j=-1;j<2;j+=2){double px=0,py=0;for(int i=0;i<=200;i++){double u=i*6.28319/200,v=.4*j,r=1+v*cos(u/2),X=96+r*cos(u)*55,Y=32+r*sin(u)*18-v*sin(u/2)*30;if(i)L(px,py,X,Y);px=X;py=Y;}}} }
static void SC_29(int var) { char t[40]; (void)t; (void)var; 
 sky("01_earth_moon",60);ball(70,32,26,2,-.7,.6);ball(150,20,7,2,-.7,.6);W(130,52,"EARTH + MOON"); }
static void SC_30(int var) { char t[40]; (void)t; (void)var; 
 sky("02_saturn",50);ring(96,32,50,13,0);ring(96,32,43,11,0);ball(96,32,20,1,-.6,.7);ring(96,32,50,13,1);ring(96,32,43,11,1);ring(96,32,46,12,1);W(3,2,"SATURN"); }
static void SC_31(int var) { char t[40]; (void)t; (void)var; 
 sky("03_jupiter",50);ball(96,32,30,1,-.5,.8);W(3,2,"JUPITER"); }
static void SC_32(int var) { char t[40]; (void)t; (void)var; 
 sky("04_mars",50);ball(46,32,27,2,-.65,.65);W(84,6,"MARS");W(84,20,"R 3390 km");W(84,31,"g 3.72 m/s²");W(84,42,"day 24h 37m");W(84,53,"year 687 d"); }
static void SC_33(int var) { char t[40]; (void)t; (void)var; 
 sky("05_sun",40);ball(96,32,24,3,0,1);for(int i=0;i<24;i++){double a=i*.2618;int l=30+(i%3)*4;gfx_line(96+26*cos(a),32+26*sin(a),96+l*cos(a),32+l*sin(a),0);}W(3,2,"SUN"); }
static void SC_34(int var) { char t[40]; (void)t; (void)var; 
 sky("06_solar_system",30);ball(96,32,6,3,0,1);{const char*nm[]={"Me","V","E","Ma"};for(int i=0;i<4;i++){double a=20+i*22,b=a*.34,t=1+i*1.7;for(int k=0;k<200;k++){double u=k*.0314;if(k%3==0)dot(96+a*cos(u),32+b*sin(u),0);}ball(96+a*cos(t),32+b*sin(t),3,0,-.3,.9);W(100+a*cos(t),28+b*sin(t),nm[i]);}} }
static void SC_35(int var) { char t[40]; (void)t; (void)var; 
 sky("07_galaxy",25);for(int i=0;i<1600;i++){double r=rn(1000)/1000.0,arm=(i&1)*3.14159,t=arm+r*7+(rn(100)-50)/130.0*(1-r*.5);dot(96+r*88*cos(t),32+r*30*sin(t),0);}for(int i=0;i<200;i++)dot(96+rn(17)-8,32+rn(7)-3,0); }
static void SC_36(int var) { char t[40]; (void)t; (void)var; 
 sky("08_black_hole",70);for(int i=0;i<1500;i++){double t=rn(628)/100.0,r=22+rn(rn(34)+1);double x=96+r*1.7*cos(t),y=32+r*.3*sin(t);if(sin(t)>0||fabs(x-96)>16)dot(x,y,0);}
 for(int i=0;i<500;i++){double t=3.14159+rn(314)/100.0,r=18+rn(6);dot(96+r*cos(t),32+r*sin(t),0);}ball(96,32,14,0,0,0);gfx_hline(58,134,37,0);W(3,2,"BLACK HOLE"); }
static void SC_37(int var) { char t[40]; (void)t; (void)var; 
 sky("09_orion",45);{int p[7][2]={{70,12},{112,15},{86,31},{94,33},{102,35},{76,55},{120,52}};int e[][2]={{0,2},{1,4},{2,3},{3,4},{2,5},{4,6},{0,1}};for(int i=0;i<7;i++)gfx_line(p[e[i][0]][0],p[e[i][0]][1],p[e[i][1]][0],p[e[i][1]][1],0);for(int i=0;i<7;i++)gfx_fill(p[i][0]-1,p[i][1]-1,3,3,0);}W(3,2,"ORION");W(14,14,"Betelgeuse");W(128,52,"Rigel"); }
static void SC_38(int var) { char t[40]; (void)t; (void)var; 
 sky("10_moon_phases",30);{double a[5]={1.9,1.2,0,-1.2,-1.9};for(int i=0;i<5;i++)ball(22+i*37,32,15,2,sin(-a[i]),cos(a[i]));}W(3,54,"MOON PHASES"); }
static void SC_39(int var) { char t[40]; (void)t; (void)var; 
 sky("11_kepler_orbit",30);{double a=70,e=.6,b=a*sqrt(1-e*e);for(int k=0;k<500;k++){double u=k*.01257;dot(96+a*cos(u),32+b*.5*sin(u),0);}ball(96+a*e,32,6,3,0,1);ball(96+a*cos(2.3),32+b*.5*sin(2.3),4,0,.5,.8);}W(3,2,"ORBIT e=0.6"); }
static void SC_40(int var) { char t[40]; (void)t; (void)var; 
 cur="12_tree_3d";gfx_clear();branch(0,0,0,0,1.5708,19,4);S(3,2,"3D TREE"); }
static void SC_41(int var) { char t[40]; (void)t; (void)var; 
 cur="13_flower_3d";gfx_clear();for(int i=0;i<900;i++){double t=i*.0628,r=cos(4*t)*(.35+.65*i/900.0),x=r*cos(t),y=r*sin(t),z=r*r*.6;gfx_px(lround(96+x*58),lround(38+y*24-z*22),2);}S(3,2,"3D FLOWER"); }
static void SC_42(int var) { char t[40]; (void)t; (void)var; 
 card("01_andromeda","ANDROMEDA M31","2.5 million ly","1 trillion stars","spiral galaxy");spiral(44,32,42,.34,-.45,1500);cloud(44,32,11,6,350);ball(44,32,3,3,0,1);ball(62,48,2,0,0,1);ball(30,14,1,0,0,1); }
static void SC_43(int var) { char t[40]; (void)t; (void)var; 
 sky("02_find_andromeda",35);{int p[5][2]={{120,14},{137,33},{152,24},{168,44},{184,28}};for(int i=0;i<4;i++)gfx_line(p[i][0],p[i][1],p[i+1][0],p[i+1][1],0);for(int i=0;i<5;i++)star(p[i][0],p[i][1],2);}cloud(52,42,12,4,120);for(int x=62;x<130;x+=6)gfx_hline(x,x+2,42-(x-62)/6,0);W(3,2,"FIND M31");W(34,50,"M31");W(128,52,"Cassiopeia"); }
static void SC_44(int var) { char t[40]; (void)t; (void)var; 
 sky("03_collision",40);spiral(58,30,40,.45,.5,800);spiral(136,36,32,.5,-.6,600);gfx_line(84,32,102,33,0);gfx_line(112,34,104,33,0);W(3,54,"MILKY WAY + M31, FUTURE"); }
static void SC_45(int var) { char t[40]; (void)t; (void)var; 
 sky("04_milky_way_side",30);cloud(96,32,92,6,1500);cloud(96,32,20,14,700);gfx_fill(140,32,3,3,0);gfx_line(141,30,150,14,0);W(146,5,"YOU");W(3,2,"MILKY WAY"); }
static void SC_46(int var) { char t[40]; (void)t; (void)var; 
 card("05_orion_nebula","ORION NEBULA","M42","about 1,340 ly","stars forming");cloud(44,34,34,24,700);cloud(36,28,20,12,500);cloud(56,42,16,10,200);star(42,32,3);star(48,35,2); }
static void SC_47(int var) { char t[40]; (void)t; (void)var; 
 card("06_crab_nebula","CRAB NEBULA","M1","about 6,500 ly","seen in 1054");cloud(44,32,34,22,450);for(int i=0;i<14;i++){double t=i*.45,x=44,y=32;for(int k=0;k<6;k++){double nx=x+5.5*cos(t)+rn(5)-2,ny=y+3.8*sin(t)+rn(5)-2;gfx_line(x,y,nx,ny,0);x=nx;y=ny;}} }
static void SC_48(int var) { char t[40]; (void)t; (void)var; 
 card("07_pleiades","PLEIADES","M45","about 440 ly","star cluster");{int p[7][3]={{30,30,3},{46,36,4},{58,24,2},{22,42,2},{38,18,2},{60,40,3},{14,28,2}};for(int i=0;i<7;i++){cloud(p[i][0],p[i][1],8,6,35);star(p[i][0],p[i][1],p[i][2]);}} }
static void SC_49(int var) { char t[40]; (void)t; (void)var; 
 sky("08_big_dipper",40);{int p[8][2]={{14,44},{36,38},{54,39},{74,42},{80,56},{108,55},{112,36},{170,9}};for(int i=0;i<6;i++)gfx_line(p[i][0],p[i][1],p[i+1][0],p[i+1][1],0);gfx_line(74,42,112,36,0);for(int i=0;i<8;i++)star(p[i][0],p[i][1],2);for(int i=1;i<9;i+=1)dot(112+i*6.4,36-i*3,0);}W(3,2,"BIG DIPPER");W(130,14,"Polaris"); }
static void SC_50(int var) { char t[40]; (void)t; (void)var; 
 card("09_pulsar","PULSAR","neutron star","spins fast","beams sweep");ball(44,32,9,0,-.5,.8);for(int i=-3;i<=3;i++){gfx_line(48,25,70+i*3,2-i,0);gfx_line(40,39,18+i*3,62-i,0);}ring(44,32,26,8,1); }
static void SC_51(int var) { char t[40]; (void)t; (void)var; 
 sky("10_comet",45);ball(150,42,6,3,0,1);for(int i=0;i<900;i++){double r=rn(1000)/1000.0;r*=r;dot(148-r*130,41-r*30+(rn(100)-50)*r*.2,0);}for(int x=0;x<130;x+=2)dot(146-x,42-x*.12,0);W(3,54,"COMET: two tails"); }
static void SC_52(int var) { char t[40]; (void)t; (void)var; 
 card("11_uranus","URANUS","R 25,362 km","year 84 y","tilt 98°");ring(44,32,8,30,0);ball(44,32,22,0,-.6,.75);ring(44,32,8,30,1); }
static void SC_53(int var) { char t[40]; (void)t; (void)var; 
 card("12_neptune","NEPTUNE","R 24,622 km","year 165 y","fast winds");ball(44,32,24,1,-.6,.7); }
static void SC_54(int var) { char t[40]; (void)t; (void)var; 
 sky("13_eclipse",30);for(int i=0;i<1200;i++){double t=rn(628)/100.0,r=21+(rn(100)*rn(100))/700.0;dot(96+r*cos(t),32+r*sin(t),0);}gfx_fill(0,0,0,0,0);for(int y=-20;y<=20;y++){int h=(int)sqrt(400-y*y);gfx_hline(96-h,96+h,32+y,2);}ball(113,21,1,3,0,1);W(3,2,"SOLAR ECLIPSE"); }
static void SC_55(int var) { char t[40]; (void)t; (void)var; 
 sky("14_asteroid_belt",15);ball(96,32,6,3,0,1);for(int i=0;i<700;i++){double t=rn(628)/100.0,r=55+rn(16);dot(96+r*cos(t),32+r*.34*sin(t),0);}for(int k=0;k<300;k++){double u=k*.021;if(k%3==0){dot(96+32*cos(u),32+11*sin(u),0);dot(96+90*cos(u),32+30*sin(u),0);}}ball(124,37,3,0,0,1);ball(20,42,5,1,0,1);W(3,2,"ASTEROID BELT"); }
static void SC_56(int var) { char t[40]; (void)t; (void)var; 
 cur="15_hr_diagram";gfx_clear();gfx_vline(12,2,54,2);gfx_hline(12,188,54,2);for(int i=0;i<170;i++){double u=rn(100)/100.0;dot(22+u*150+rn(9)-4,8+u*42+rn(7)-3,2);}for(int i=0;i<40;i++)dot(130+rn(30),12+rn(10),2);for(int i=0;i<25;i++)dot(40+rn(30),40+rn(8),2);S(104,4,"giants");S(30,30,"dwarfs");S(84,20,"main sequence");S(14,57,"hot");SR(188,57,"cool");S(1,2,"L"); }
static void SC_57(int var) { char t[40]; (void)t; (void)var; 
 frame("16_light_time","LIGHT TRAVEL",0,0,"NEXT",0);kv(0,"Moon","1.3 s");kv(1,"Sun","8 min 19 s");kv(2,"Andromeda","2.5 million y"); }
const scene_t SCENES[] = {
  { "01_life", "fractal", SC_0, 0 },
  { "02_rule30", "fractal", SC_1, 0 },
  { "03_mandelbrot", "fractal", SC_2, 0 },
  { "04_julia", "fractal", SC_3, 1 },
  { "05_sierpinski", "fractal", SC_4, 0 },
  { "06_ant", "fractal", SC_5, 0 },
  { "07_lorenz", "fractal", SC_6, 0 },
  { "08_fern", "fractal", SC_7, 0 },
  { "09_ulam", "fractal", SC_8, 0 },
  { "10_sandpile", "fractal", SC_9, 0 },
  { "11_maze_gen", "fractal", SC_10, 0 },
  { "12_donut", "fractal", SC_11, 0 },
  { "13_dragon", "fractal", SC_12, 0 },
  { "14_lissajous", "fractal", SC_13, 0 },
  { "01_pascal_triangle", "wonder", SC_14, 0 },
  { "02_pascal_pyramid", "wonder", SC_15, 0 },
  { "03_euclid_gcd", "wonder", SC_16, 0 },
  { "04_euclid_tiles", "wonder", SC_17, 0 },
  { "05_euclid_triangle", "wonder", SC_18, 0 },
  { "06_tesseract", "wonder", SC_19, 0 },
  { "07_tesseract_turned", "wonder", SC_20, 1 },
  { "08_hyperbola", "wonder", SC_21, 0 },
  { "09_golden_spiral", "wonder", SC_22, 0 },
  { "10_sunflower", "wonder", SC_23, 0 },
  { "11_fibonacci", "wonder", SC_24, 0 },
  { "12_koch", "wonder", SC_25, 0 },
  { "13_pythagoras_tree", "wonder", SC_26, 0 },
  { "14_collatz", "wonder", SC_27, 0 },
  { "15_mobius", "wonder", SC_28, 0 },
  { "01_earth_moon", "cosmos", SC_29, 0 },
  { "02_saturn", "cosmos", SC_30, 0 },
  { "03_jupiter", "cosmos", SC_31, 0 },
  { "04_mars", "cosmos", SC_32, 0 },
  { "05_sun", "cosmos", SC_33, 0 },
  { "06_solar_system", "cosmos", SC_34, 0 },
  { "07_galaxy", "cosmos", SC_35, 0 },
  { "08_black_hole", "cosmos", SC_36, 0 },
  { "09_orion", "cosmos", SC_37, 0 },
  { "10_moon_phases", "cosmos", SC_38, 0 },
  { "11_kepler_orbit", "cosmos", SC_39, 0 },
  { "12_tree_3d", "cosmos", SC_40, 0 },
  { "13_flower_3d", "cosmos", SC_41, 0 },
  { "01_andromeda", "cosmos", SC_42, 0 },
  { "02_find_andromeda", "cosmos", SC_43, 0 },
  { "03_collision", "cosmos", SC_44, 0 },
  { "04_milky_way_side", "cosmos", SC_45, 0 },
  { "05_orion_nebula", "cosmos", SC_46, 0 },
  { "06_crab_nebula", "cosmos", SC_47, 0 },
  { "07_pleiades", "cosmos", SC_48, 0 },
  { "08_big_dipper", "cosmos", SC_49, 0 },
  { "09_pulsar", "cosmos", SC_50, 0 },
  { "10_comet", "cosmos", SC_51, 0 },
  { "11_uranus", "cosmos", SC_52, 0 },
  { "12_neptune", "cosmos", SC_53, 0 },
  { "13_eclipse", "cosmos", SC_54, 0 },
  { "14_asteroid_belt", "cosmos", SC_55, 0 },
  { "15_hr_diagram", "cosmos", SC_56, 0 },
  { "16_light_time", "cosmos", SC_57, 0 },
};
const int NSCENES = 58;
