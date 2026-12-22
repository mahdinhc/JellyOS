/* Theories > Chaos & Chance: 11 pictures, each drawn on demand. Shared helpers: th_lib.h. */
#include "th_lib.h"

static void lorenz_pts(double *X,double *Z,int n){double x=1,y=1,z=1,dt=.006;for(int i=0;i<n;i++){double dx=10*(y-x),dy=x*(28-z)-y,dz=x*y-8.0/3*z;x+=dx*dt;y+=dy*dt;z+=dz*dt;X[i]=x;Z[i]=z;}}
static void p01(void){
 frame("01_butterfly","BUTTERFLY EFFECT","Lorenz 1963",0,0,0);
 static double ax[2400],az[2400],bx[2400],bz[2400];double x=1,y=1,z=1,x2=1.001,y2=1,z2=1,dt=.006;
 for(int i=0;i<2400;i++){double dx=10*(y-x),dy=x*(28-z)-y,dz=x*y-8.0/3*z;x+=dx*dt;y+=dy*dt;z+=dz*dt;ax[i]=x;
  dx=10*(y2-x2);dy=x2*(28-z2)-y2;dz=x2*y2-8.0/3*z2;x2+=dx*dt;y2+=dy*dt;z2+=dz*dt;bx[i]=x2;}
 (void)az;(void)bz;gfx_hline(6,186,32,1);for(int i=300;i<2400;i+=2){int X=6+(i-300)*180/2100;px(X,(int)lround(32-ax[i]*1.4),2);px(X,(int)lround(32-bx[i]*1.4),1);}
 S(2,57,"start 0.1% apart: paths split");
}
static void p02(void){
 frame("02_lorenz","LORENZ ATTRACTOR","chaos",0,0,0);
 static double X[3500],Z[3500];lorenz_pts(X,Z,3500);for(int i=1;i<3500;i++)ln(96+X[i-1]*3.2,58-Z[i-1]*1.05,96+X[i]*3.2,58-Z[i]*1.05,2);
}
static void p03(void){
 frame("03_logistic","LOGISTIC MAP","x → r x (1-x)",0,0,0);
 gfx_hline(10,186,56,1);for(int c=0;c<176;c++){double r=2.8+c/175.0*1.2,x=.5;for(int i=0;i<80;i++)x=r*x*(1-x);for(int i=0;i<40;i++){x=r*x*(1-x);px(10+c,56-(int)(x*44),2);}}
 S(12,10,"1 value");S(60,10,"2");S(104,10,"4");S(150,10,"chaos");
}
static void p04(void){
 frame("04_prisoner","PRISONER'S DILEMMA","game theory",0,0,0);
 gfx_rect(60,18,100,34,2);gfx_hline(60,160,35,1);gfx_vline(110,18,52,1);
 S(76,10,"silent");S(126,10,"betray");S(6,23,"you silent");S(6,40,"you betray");
 S(76,23,"3 , 3");S(126,23,"0 , 5");S(76,40,"5 , 0");S(126,40,"1 , 1");gfx_rect(113,37,44,13,2);S(2,57,"payoffs: you, other. Nash: 1 , 1");
}
static void p05(void){
 frame("05_bayes","BAYES' THEOREM","update beliefs",0,0,0);
 T(6,12,"P(A|B)=P(B|A)P(A)/P(B)");gfx_hline(4,188,26,1);
 S(6,30,"1% have a disease; test is 90% right");S(6,40,"and 9% false alarms: a positive");S(6,50,"means only about 9% chance");
}
static void p06(void){
 frame("06_clt","CENTRAL LIMIT","bell curve emerges",0,0,0);
 int cnt[25]={0};for(int a=1;a<=6;a++)for(int b=1;b<=6;b++)for(int c=1;c<=6;c++)for(int d=1;d<=6;d++)cnt[a+b+c+d]++;
 gfx_hline(10,186,52,2);for(int s=4;s<=24;s++){int x=14+(s-4)*8,h=cnt[s]*38/146;gfx_fill(x,52-h,6,h,2);}
 {double qx=0,qy=0;for(int x=14;x<=180;x++){double s=4+(x-14)/8.0,m=14,sd=3.42,y=52-exp(-pow((s-m)/sd,2)/2)*38;if(x>14)ln(qx,qy,x,y,1);qx=x;qy=y;}}
 S(20,10,"sum of 4 dice");
}
static void p07(void){
 frame("07_lln","LAW OF LARGE NUMBERS","coin flips",0,0,0);
 gfx_hline(10,186,32,1);gfx_vline(10,10,54,2);double sum=0,qx=10,qy=32;for(int n=1;n<=170;n++){sum+=rn(2);double m=sum/n,y=32-(m-.5)*52,x=10+n;if(y<10)y=10;if(y>54)y=54;ln(qx,qy,x,y,2);qx=x;qy=y;}
 S(14,11,"share of heads");SR(186,35,"0.5");SR(186,56,"flips");
}
static void p08(void){
 frame("08_normal","NORMAL DISTRIBUTION","68-95-99.7",0,0,0);
 gfx_hline(10,186,52,2);for(int x=10;x<=186;x++){double u=(x-98)/22.0,y=52-exp(-u*u/2)*38;if(fabs(u)<=1)gfx_vline(x,(int)y,52,1);ln(x,y,x,y,2);}
 S(80,28,"68%");S(20,14,"95% within 2σ");S(110,14,"99.7% within 3σ");
}
static void p09(void){
 frame("09_entropy","INFORMATION","Shannon 1948",0,0,0);
 gfx_hline(14,186,52,2);gfx_vline(14,10,52,2);double qx=0,qy=0;for(int x=16;x<=184;x++){double p=(x-14)/172.0,h=-(p*log(p)+(1-p)*log(1-p))/log(2);double y=52-h*38;if(x>16)ln(qx,qy,x,y,2);qx=x;qy=y;}
 S(20,10,"bits");SR(186,55,"chance of heads");S(72,32,"fair coin: 1 bit");
}
static void p10(void){
 frame("10_birthday","BIRTHDAY PARADOX","23 people",0,0,0);
 gfx_hline(14,186,52,2);gfx_vline(14,10,52,2);double qx=14,qy=52;for(int n=1;n<=60;n++){double p=1;for(int k=0;k<n;k++)p*=(365.0-k)/365;double x=14+n*2.8,y=52-(1-p)*42;ln(qx,qy,x,y,2);qx=x;qy=y;}
 dline(14,31,78,31,1);dline(78,31,78,52,1);S(20,12,"shared birthday?");S(84,40,"23: over 50%");S(130,26,"60: 99%");
}
static void p11(void){
 frame("11_monty","MONTY HALL","switch doors",0,0,0);
 for(int i=0;i<3;i++){int x=20+i*44;gfx_rect(x,14,30,38,2);S(x+12,17,i==0?"1":i==1?"2":"3");}
 gfx_fill(66,34,26,16,2);W(70,38,"goat");S(2,57,"switching wins 2 times in 3");
}
static void (*const PIC[])(void)={p01,p02,p03,p04,p05,p06,p07,p08,p09,p10,p11};
void th_art_chaos(int i){th_begin(i);PIC[i]();}
