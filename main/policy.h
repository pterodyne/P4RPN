#pragma once
static inline int timeout_valid(int t){return t==10 || t==30 || t==60 || t==120;}
static inline int expired(unsigned ms,int t){return ms>=1000u*t;}
static inline int measure(int (*read_mv)(void)){
    int sum=0;
    for(int i=0;i<16;i++){
        int mv=read_mv();
        if(mv<=0 || mv>1600)return 0;
        sum+=mv;
    }
    int bat=(sum*3+8)/16;
    return bat>=2400 && bat<=4350?bat:0;
}
static inline int tint(int mv){
    return !mv?0x999999:mv<3600?0xff5036:mv<=3900?0xffbf58:0x62df99;
}
