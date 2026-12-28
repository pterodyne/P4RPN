#include <assert.h>
#include "main/policy.h"
static int sample,fail;
static int read_mv(void){return fail?-1:sample;}
int main(void){
 assert(timeout_valid(10)&&timeout_valid(30)&&timeout_valid(60)&&timeout_valid(120));
 assert(!timeout_valid(0)&&!timeout_valid(20));
 assert(!expired(9999,10)&&expired(10000,10));
 sample=1300;assert(measure(read_mv)==3900);fail=1;assert(!measure(read_mv));
 fail=0;sample=1400;assert(measure(read_mv)==4200);
 assert(tint(3599)==0xff5036 && tint(3600)==0xffbf58 && tint(3900)==0xffbf58 && tint(3901)==0x62df99);
}
