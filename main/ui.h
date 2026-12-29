#pragma once
#include "lvgl.h"
typedef struct {uint8_t lcd,comma,brightness,grouping,hide_stack;} DisplayPrefs;
extern DisplayPrefs prefs;
bool save_display(void);
bool save_timeout(int seconds);
bool light(bool on);
void panel(int seconds,int turns,bool lefty);
bool save_lefty(bool enabled);
void battery(int mv);
bool rotate_and_restart(int turns);
static inline lv_point_t logical(lv_point_t pt,int turns){
    if(turns==1)return (lv_point_t){pt.y,479-pt.x};
    if(turns==2)return (lv_point_t){479-pt.x,799-pt.y};
    if(turns==3)return (lv_point_t){799-pt.y,pt.x};
    return pt;
}
