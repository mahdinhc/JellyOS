/* Theories > Life & Earth: 10 pictures, each drawn on demand. Shared helpers: th_lib.h. */
#include "th_lib.h"

static void bug(int x,int y,int dark){if(dark)ell(x,y,4,2.5,2);else ell(x,y,4,2.5,2);if(dark)gfx_fill(x-3,y-1,7,3,2);ln(x+4,y,x+7,y-1,2);}
static void p01(void){
 frame("01_selection","NATURAL SELECTION","Darwin 1859",0,0,0);
 for(int r=0;r<3;r++){int y=16+r*14,n=r==0?10:r==1?7:4;for(int i=0;i<n;i++){bug(14+i*14,y,(i*7+r)%3==0?0:1);}}
 gfx_hline(0,191,22,1);gfx_hline(0,191,36,1);S(150,12,"gen 1");S(150,26,"gen 2");S(150,40,"gen 3");S(2,57,"suited traits survive, spread");
}
static void tree(double x,double y,double a,double len,int n){double x2=x+len*cos(a),y2=y+len*sin(a);ln(x,y,x2,y2,2);if(n){tree(x2,y2,a-.5,len*.72,n-1);tree(x2,y2,a+.5,len*.72,n-1);}else disc((int)x2,(int)y2,1,2);}
static void p02(void){
 frame("02_tree","TREE OF LIFE","common ancestry",0,0,0);
 tree(96,54,-PI/2,12,4);S(2,12,"one ancestor");S(2,57,"every species shares one root");
}
static void p03(void){
 frame("03_dna","DNA","Watson & Crick 1953",0,0,0);
 double q1=0,q2=0;for(int x=10;x<=100;x++){double y1=34+14*sin(x*.2),y2=34-14*sin(x*.2);if(x>10){ln(x-1,q1,x,y1,2);ln(x-1,q2,x,y2,2);}q1=y1;q2=y2;if(x%6==0)ln(x,y1,x,y2,1);}
 S(112,12,"A pairs with T");S(112,22,"G pairs with C");S(112,34,"3 billion pairs");S(112,43,"in a human cell");
}
static void p04(void){
 frame("04_dogma","CENTRAL DOGMA","Crick 1958",0,0,0);
 gfx_rect(6,24,40,16,2);S(18,29,"DNA");gfx_rect(76,24,40,16,2);S(90,29,"RNA");gfx_rect(146,24,40,16,2);S(150,29,"protein");
 gfx_hline(46,76,32,2);gfx_tri(72,29,3,3,2);gfx_hline(116,146,32,2);gfx_tri(142,29,3,3,2);S(46,16,"copy");S(108,16,"build");S(2,57,"genes make proteins");
}
static void p05(void){
 frame("05_cell","CELL THEORY","1839",0,0,0);
 ell(48,34,40,22,2);ell(48,34,13,10,2);disc(48,34,3,2);for(int i=0;i<4;i++){double a=i*1.6+.4;rell(48+27*cos(a),34+13*sin(a),5,3,a,2);}
 S(94,14,"all life: cells");S(94,24,"cells come from");S(94,33,"other cells");S(94,45,"cell = unit of life");
}
static void p06(void){
 frame("06_germ","GERM THEORY","Pasteur, Koch",0,0,0);
 ell(50,34,38,22,2);ell(50,34,34,18,1);for(int i=0;i<16;i++){double a=rn(628)/100.0,r=rn(26);disc(lround(50+r*cos(a)),lround(34+r*sin(a)*.6),1,2);}
 for(int i=0;i<4;i++){rell(130+i*14,22+((i&1)?10:0),6,2,i*.6,2);}S(94,40,"germs cause disease");S(2,57,"washing and heat stop the spread");
}
static void p07(void){
 frame("07_plates","PLATE TECTONICS","1960s",0,0,0);
 gfx_fill(0,40,192,14,1);gfx_fill(0,30,86,8,2);gfx_fill(96,30,96,8,2);gfx_fill(86,32,10,14,1);
 arrow(80,34,50,34,0);arrow(102,34,132,34,0);arc(50,46,14,5,PI,2*PI,2);arc(140,46,14,5,PI,2*PI,2);
 S(2,12,"ridge");S(84,12,"plates move cm a year");S(60,43,"mantle");S(2,57,"hot rock flows, plates drift");
}
static void p08(void){
 frame("08_pangaea","CONTINENTAL DRIFT","Wegener 1912",0,0,0);
 ell(48,34,28,16,2);arrow(80,34,102,34,2);gfx_fill(0,0,0,0,2);ell(130,24,14,10,2);ell(160,42,12,8,2);ell(120,46,9,6,2);ell(170,22,9,7,2);
 S(30,31,"one land");S(2,57,"250 million years ago: Pangaea");
}
static void p09(void){
 frame("09_atom_models","ATOMIC THEORY","1803 to 1926",0,0,0);
 const char*nm[4]={"Dalton","Thomson","Rutherford","Quantum"},*ds[4]={"ball","pudding","nucleus","cloud"};int c[4]={24,72,120,168};
 for(int i=0;i<4;i++){S(c[i]-TW(s_,nm[i])/2,40,nm[i]);S(c[i]-TW(s_,ds[i])/2,50,ds[i]);}
 disc(24,24,8,2);ell(72,24,9,9,2);for(int i=0;i<5;i++)disc(67+i*2,20+(i*5)%9,1,2);
 disc(120,24,2,2);ell(120,24,10,10,1);disc(130,24,1,2);
 for(int i=0;i<250;i++){double r=-log((rn(1000)+1)/1001.0)*4,t=rn(628)/100.0;px(lround(168+r*cos(t)),lround(24+r*sin(t)),2);}
}
static void p10(void){
 frame("10_mendel","INHERITANCE","Mendel 1866",0,0,0);
 gfx_rect(40,16,70,36,2);gfx_hline(40,110,34,1);gfx_vline(75,16,52,1);
 S(54,8,"A");S(90,8,"a");S(30,22,"A");S(30,40,"a");S(53,22,"AA");S(88,22,"Aa");S(53,40,"Aa");S(88,40,"aa");
 S(122,22,"3 show A");S(122,32,"1 shows a");S(2,57,"Aa x Aa gives 3:1");
}
static void (*const PIC[])(void)={p01,p02,p03,p04,p05,p06,p07,p08,p09,p10};
void th_art_life(int i){th_begin(i);PIC[i]();}
