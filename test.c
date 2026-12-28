#include <stdio.h>
#include <assert.h>
#include <math.h>
#include "main/calc.h"
int main(void){
 keys("C90090j");assert(err);
 keys("C1170j");assert(err);
 keys("C1170hj");assert(err);
 keys("C1170.01j");assert(!err && x<0);
 keys("CAA1300j");assert(err);
 keys("C1300hj");assert(err);
 keys("C1300.01j");assert(!err && x<0);
 keys("CA");
 keys("C2p*");assert(x==2*M_PI);
 keys("C7S12R1");assert(x==7 && y==2);
 keys("C3q2L");assert(x==3 && y==2);
 keys("C2=p");assert(x==M_PI && y==2 && z==0);
 keys("C"); keys("3=4+5*"); assert(x==35 && last==5);
 keys("C1=2=3=4-"); assert(x==-1 && y==2 && z==1 && t==1);
 keys("C3=q4q+r"); assert(x==5);
 keys("C30s"); assert(fabs(x-.5)<1e-12);
 keys("C2Eh3S7cR7"); assert(x==.002);
 keys("C8=0/"); assert(err && y==8); keys("c2/"); assert(x==4);
 keys("C200=15%+"); assert(x==230);
 keys("C2=3^"); assert(x==8); keys("L"); assert(x==3 && y==8);
 keys("C1=2=3=4d"); assert(x==3 && t==4); keys("u"); assert(x==4);
 keys("C9");press(10);press(0);assert(x==81 && !shift);
 keys("C");press(31);press(15);press(32);press(35);assert(x==3);
 keys("C12=");press(39);press(5);press(2);assert(fabs(x-30.48)<1e-10 && y==12 && last==12);
 press(39);keys("C1=");press(5);press(2);assert(fabs(x-3.785411784)<1e-12);
 press(39);keys("C1=");press(6);press(3);assert(x==.45359237);
 press(39);keys("C32=");press(1);press(0);assert(x==0);press(0);press(2);assert(x==273.15);
 press(0);press(39);assert(src==-1 && page==5);press(13);assert(!page);
 int count=0;
 for(press(39);page;press(39)){
  for(int i=0;i<13 && *unit(i);i++)for(int k=0;k<13 && *unit(k);k++){
   keys("C42=");press(i);assert(src==i && x==42);press(k);assert(dst==k && !err);
   press(k);press(i);assert(fabs(x-42)<1e-9 && y==42);count++;
  }
 }
 assert(count>1000);press(0);assert(fabs(x-sqrt(42))<1e-9);
 printf("%d pairs passed\n",count);
}
