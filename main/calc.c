#include "calc.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
double x,y,z,t,last;
char entry[24],pending;
int angle,err,shift,solo;
static int lift;
static void push(void){t=z;z=y;y=x;}
void keys(const char *s){while(*s)key(*s++);}
static double reg[10];
static unsigned occupied;
double history[3];
int history_count;
static void record_result(void){
    history[2]=history[1];history[1]=history[0];history[0]=x;
    if(history_count<3)history_count++;
}
int read_slot(int i,double *value){
    if(i<0 || i>=10 || !value || !(occupied & (1u<<i)))return 0;
    *value=reg[i];return 1;
}
void store_slot(int i,double value){
    if(i<0 || i>=10)return;
    reg[i]=value;occupied|=1u<<i;
}
static void recall(double v){if(lift)push();x=v;lift=1;}
void key(char k){
    int n=strlen(entry),digit=k>='0' && k<='9';
    char *e=strchr(entry,'E');
    if(k=='C'){x=y=z=t=last=0;err=lift=pending=entry[0]=0;return;}
    if(err){err=0;if(k!='c')return;}
    if(pending){
        char op=pending;pending=0;
        if(!digit)return;
        if(op=='S'){store_slot(k-'0',x);lift=1;}else recall(reg[k-'0']);
        return;
    }
    if(k=='V'){solo=!solo;return;}
    if(k=='A'){angle=(angle+1)%3;return;}
    if(k=='c'){entry[0]=0;x=0;lift=0;return;}
    if(k=='b'){
        if(n)entry[--n]=0;
        if(n==1 && *entry=='-')entry[0]=0;
        x=strtod(entry,NULL);lift=0;return;
    }
    if(digit || k=='.' || k=='E' || (k=='h' && n)){
        if(!n && lift)push();
        lift=0;
        if(k=='h'){
            char *s=e?e+1:entry;
            if(*s=='-')memmove(s,s+1,strlen(s));
            else {memmove(s+1,s,strlen(s)+1);*s='-';}
        }else if(k=='E'){
            if(e)return;
            if(!n)strcpy(entry,"1");
            strcat(entry,"E");
        }else{
            if(k=='.' && (e || strchr(entry,'.')))return;
            if(!n && k=='.')entry[n++]='0';
            if(e ? strlen(e+1+(e[1]=='-'))>=2 : n>=12+(entry[0]=='-'))return;
            entry[n]=k;entry[n+1]=0;
        }
        x=strtod(entry,NULL);return;
    }
    entry[0]=0;
    if(n && (k=='p'||k=='L'||k=='R'))lift=1;
    if(k=='S'||k=='R'){pending=k;return;}
    if(k=='='){push();lift=0;return;}
    if(k=='L'||k=='p'){recall(k=='L'?last:M_PI);return;}
    lift=1;
    double v=x,unit=angle==0?M_PI/180:angle==1?1:M_PI/200;
    switch(k){
    case 'w':x=y;y=v;return;
    case 'd':x=y;y=z;z=t;t=v;return;
    case 'u':x=t;t=z;z=y;y=v;return;
    case 'h':x=-x;return;
    case '+':v=y+x;break; case '-':v=y-x;break;
    case '*':v=y*x;break; case '/':v=y/x;break;
    case '^':v=pow(y,x);break; case 'm':v=fmod(y,x);break;
    case '%':v=y*(x/100);break;
    case 'r':v=sqrt(x);break; case 'q':v=x*x;break;
    case 'i':v=1/x;break; case 'a':v=fabs(x);break;
    case 'l':v=log(x);break;case 'e':v=exp(x);break;
    case 'g':v=log10(x);break;case 'P':v=pow(10,x);break;
    case 's':v=sin(x*unit);break; case 'o':v=cos(x*unit);break;
    case 'j':
        if(angle==1)v=fabs(cos(x*unit))<1e-15?NAN:tan(x*unit);
        else{
            double period=angle==0?180:200;
            double reduced=fmod(x,period);
            v=fabs(reduced)==period/2?NAN:tan(reduced*unit);
        }
        break;
    case 'I':v=asin(x)/unit;break;case 'O':v=acos(x)/unit;break;
    case 'J':v=atan(x)/unit;break;
    case '!':v=x>=0 && x<=170 && floor(x)==x?tgamma(x+1):NAN;break;
    case 'N':v=trunc(x);break;case 'F':v=x-trunc(x);break;
    default:return;
    }
    if(!isfinite(v)){err=1;return;}
    if(strchr("+-*/^m",k)){y=z;z=t;}
    last=x;x=v;record_result();
}

const Cap caps[40]={
 {'r',"SQRT",'q',"x^2"},{'^',"y^x",'!',"n!"},{'l',"LN",'e',"e^x"},{'g',"LOG",'P',"10^x"},{'i',"1/x",'a',"ABS"},
 {'s',"SIN",'I',"ASIN"},{'o',"COS",'O',"ACOS"},{'j',"TAN",'J',"ATAN"},{'w',"SWAP",'L',"LAST X"},{'d',"R dn",'u',"R up"},
 {'f',"f"},{'S',"STO",'N',"INT"},{'R',"RCL",'F',"FRAC"},{'A',"ANGLE",'V',"VIEW"},{'b',"DEL",'C',"CLR STK"},
 {'=',"ENTER"},{'=',"ENTER"},{'h',"CHS"},{'E',"EEX"},{'c',"CLx"},
 {'/',"/"},{'7',"7"},{'8',"8"},{'9',"9"},{'%',"%"},
 {'*',"x"},{'4',"4"},{'5',"5"},{'6',"6"},{'p',"PI"},
 {'-',"-"},{'1',"1"},{'2',"2"},{'3',"3"},{'L',"LAST X"},
 {'+',"+"},{'0',"0"},{'.',"."},{'m',"MOD"},{'v',"CONV"}
};
typedef struct {const char *name; double scale,zero;} Unit;
static const struct {const char *name; Unit units[13];} pages[]={
{"SCI",{{0}}},
{"Distance",{{"um",1e-6},{"mm",.001},{"cm",.01},{"m",1},{"km",1000},{"in",.0254},{"ft",.3048},{"yd",.9144},{"mi",1609.344},{"nmi",1852},{"mil",.0000254},{"dm",.1},{"nm",1e-9}}},
{"Volume",{{"mL",.001},{"cL",.01},{"L",1},{"m3",1000},{"cm3",.001},{"USgal",3.785411784},{"USqt",.946352946},{"USpt",.473176473},{"USoz",.0295735295625},{"UKgal",4.54609},{"UKpt",.56826125},{"UKoz",.0284130625},{"ft3",28.316846592}}},
{"Weight",{{"mcg",1e-9},{"mg",1e-6},{"g",.001},{"kg",1},{"tonne",1000},{"oz",.028349523125},{"lb",.45359237},{"stone",6.35029318},{"USton",907.18474},{"UKton",1016.0469088},{"ct",.0002},{"grain",.00006479891}}},
{"Temperature",{{"C",1},{"F",5./9,32},{"K",1,273.15},{"R",5./9,491.67}}},
{"Area",{{"mm2",1e-6},{"cm2",.0001},{"m2",1},{"km2",1e6},{"ha",1e4},{"in2",.00064516},{"ft2",.09290304},{"yd2",.83612736},{"mi2",2589988.110336},{"acre",4046.8564224}}},
{"Speed",{{"m/s",1},{"km/h",1./3.6},{"mph",.44704},{"knot",1852./3600},{"ft/s",.3048},{"cm/s",.01},{"ft/min",.00508},{"m/min",1./60}}},
{"Pressure",{{"Pa",1},{"hPa",100},{"kPa",1000},{"MPa",1e6},{"bar",1e5},{"mbar",100},{"psi",6894.757293168},{"atm",101325},{"torr",101325./760},{"mmHg",133.322387415},{"inHg",3386.389}}},
{"Energy",{{"J",1},{"kJ",1000},{"MJ",1e6},{"Wh",3600},{"kWh",36e5},{"cal",4.184},{"kcal",4184},{"BTU",1055.05585262},{"ft-lb",1.3558179483314}}},
{"Power",{{"W",1},{"kW",1000},{"MW",1e6},{"mW",.001},{"hp",745.69987158227},{"PS",735.49875},{"BTU/h",1055.05585262/3600}}},
{"Time",{{"ns",1e-9},{"us",1e-6},{"ms",.001},{"sec",1},{"min",60},{"hr",3600},{"day",86400},{"week",604800}}},
{"Kitchen",{{"mL",1},{"L",1000},{"UStsp",4.92892159375},{"UStbsp",14.78676478125},{"UScup",236.5882365},{"USoz",29.5735295625},{"Mtsp",5},{"Mtbsp",15},{"Mcup",250},{"UKoz",28.4130625}}}
};
int page,src=-1,dst=-1;
const char *title(void){return pages[page].name;}
const char *unit(int i){
    if(i==13)return "SCI";
    if(i<0 || i>=13)return "";
    const char *name=pages[page].units[i].name;
    return name?name:"";
}
static void convert(int i){
    if(err || !*unit(i))return;
    if(src<0 || dst>=0){src=i;dst=-1;return;}
    const Unit *a=&pages[page].units[src],*b=&pages[page].units[i];
    double v=i==src?x:(x-a->zero)*(a->scale/b->scale)+b->zero;
    if(!isfinite(v)){err=1;src=-1;return;}
    dst=i;last=x;x=v;record_result();entry[0]=0;lift=1;
}
void paste_value(double value){
    if(entry[0])lift=1;
    entry[0]=err=pending=shift=0;src=dst=-1;
    recall(value);
}
void press(int i){
    if(i<0 || i>=40)return;
    if(i==39 || (page && i==13)){
        page=i==13?0:(page+1)%(sizeof pages/sizeof pages[0]);
        shift=pending=0;src=dst=-1;return;
    }
    if(page && i<13){convert(i);return;}
    src=dst=-1;
    if(i==10){shift=!shift;return;}
    char k=shift && caps[i].alt?caps[i].alt:caps[i].code;
    shift=0;key(k);
}
