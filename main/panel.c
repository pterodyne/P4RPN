#include "ui.h"
#include "policy.h"
#include "calc.h"
#include <stdio.h>
static lv_obj_t *status,*rows[6],*led,*buttons[40],*labels[40],*gold[40];
static lv_obj_t *text(lv_obj_t *parent,const char *str,int color,const lv_font_t *font){
    lv_obj_t *l=lv_label_create(parent);
    lv_label_set_text(l,str);
    lv_obj_set_style_text_font(l,font,0);
    lv_obj_set_style_text_color(l,lv_color_hex(color),0);
    return l;
}
static int width,height;
static void refresh(void){
    char s[120];
    snprintf(s,sizeof s,"%s      %s%s",angle==0?"DEG":angle==1?"RAD":"GRAD",shift?"f   ":"",pending=='S'?"STO 0-9":pending=='R'?"RCL 0-9":"");
    if(page)snprintf(s,sizeof s,"%s   %d/11     %s%s%s",title(),page,
        src<0?"Choose FROM":unit(src),src<0?"":"  >  ",src<0?"":dst<0?"Choose TO":unit(dst));
    lv_label_set_text(status,s);
    for(int i=0;i<14;i++){
        if(gold[i])lv_obj_set_style_opa(gold[i],page?0:255,0);
        lv_label_set_text(labels[i],page?unit(i):caps[i].label);
        lv_obj_align(labels[i],LV_ALIGN_CENTER,0,page?0:caps[i].alt?9:0);
        lv_obj_set_style_text_font(labels[i],(page || (width==800 && i==13))?&lv_font_montserrat_14:&lv_font_montserrat_20,0);
        lv_obj_set_style_text_color(labels[i],lv_color_hex(!page && i==10?0x181818:0xfff9e9),0);
        int bg=!page?(i==10?0xf5af38:0x33383e):i==13?0x654333:!*unit(i)?0x25292c:
            i==dst?0x167666:i==src?0xa85424:0x304958;
        lv_obj_set_style_bg_color(buttons[i],lv_color_hex(bg),0);
    }
    lv_obj_set_style_bg_color(buttons[39],lv_color_hex(page?0x167666:0x285cb0),0);
    double levels[]={t,z,y};
    for(int i=0;i<3;i++){
        snprintf(s,sizeof s,"%c   %.10g","TZY"[i],levels[i]);
        lv_label_set_text(rows[i],solo?"":s);
        int age=2-i;
        if(age<history_count)snprintf(s,sizeof s,"H%d    %.10g",age+1,history[age]);
        else snprintf(s,sizeof s,"H%d    --",age+1);
        lv_label_set_text(rows[i+3],solo?"":s);
    }
    snprintf(s,sizeof s,"%.10g",x);
    lv_label_set_text(led,err?"Error":entry[0]?entry:s);
    lv_obj_align(led,LV_ALIGN_TOP_RIGHT,-22,solo?75:119);
}
static void tap(lv_event_t *e){press((int)(intptr_t)lv_event_get_user_data(e));refresh();}
static lv_obj_t *bat,*menu,*cover,*choice[4],*heading;
static int delay_s;
static const int times[]={10,30,60,120};
void battery(int mv){
    char buf[16]="--.--V";
    if(mv)snprintf(buf,sizeof buf,"%.2fV",mv/1000.0);
    lv_label_set_text(bat,buf);
    lv_obj_set_style_text_color(bat,lv_color_hex(tint(mv)),0);
}
static int current,next_turn;
static lv_obj_t *rotation_label,*done;
static bool lefty;
static lv_obj_t *hand,*hand_label;
static void place_wide(lv_obj_t *button,int slot){
    int half=(slot/20)^lefty;
    lv_obj_set_pos(button,8+half*396+slot%5*78,175+(slot%20)/5*75);
}
static int key_slot(int i){return i==15?38:i==39?15:i==38?16:i;}
static void settings(lv_event_t *e){
    int i=(intptr_t)lv_event_get_user_data(e);
    if(i==6){
        lefty=!lefty;
        lv_label_set_text(heading,save_lefty(lefty)?"Display timeout":"Session only - not saved");
        if(width==800)for(int j=0;j<40;j++)if(j!=16)place_wide(buttons[j],key_slot(j));
    }
    lv_label_set_text(hand_label,lefty?"Lefty (landscape): ON":"Lefty (landscape): OFF");
    lv_obj_set_style_bg_color(hand,lv_color_hex(lefty?0x167666:0x33383e),0);
    if(i==5){
        if(current!=next_turn && !rotate_and_restart(next_turn)){
            lv_label_set_text(heading,"Rotation not saved");return;
        }
        lv_obj_add_flag(menu,LV_OBJ_FLAG_HIDDEN);return;
    }
    if(i==4)next_turn=(next_turn+1)%4;
    const char *angles[]={"Rotate: 0 deg","Rotate: 90 deg","Rotate: 180 deg","Rotate: 270 deg"};
    lv_label_set_text(rotation_label,angles[next_turn]);
    lv_label_set_text(done,next_turn==current?"Done":"Apply & restart");
    if(i>=0 && i<4){
        delay_s=times[i];
        lv_label_set_text(heading,save_timeout(delay_s)?"Display timeout":"Session only - not saved");
    }
    for(int j=0;j<4;j++)lv_obj_set_style_bg_color(choice[j],lv_color_hex(times[j]==delay_s?0x167666:0x33383e),0);
    lv_obj_remove_flag(menu,LV_OBJ_FLAG_HIDDEN);
}
static void wake(lv_event_t *e){
    (void)e;
    if(light(true)){
        lv_display_trigger_activity(NULL);
        lv_obj_add_flag(cover,LV_OBJ_FLAG_HIDDEN);
    }
}
static void idle(lv_timer_t *timer){
    (void)timer;
    if(lv_obj_has_flag(cover,LV_OBJ_FLAG_HIDDEN) && expired(lv_display_get_inactive_time(NULL),delay_s)){
        lv_obj_remove_flag(cover,LV_OBJ_FLAG_HIDDEN);
        if(!light(false))wake(NULL);
    }
}
static lv_obj_t *box(lv_obj_t *parent,int x0,int y0,int width,int height,int color){
    lv_obj_t *o=lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(o,LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_pos(o,x0,y0);lv_obj_set_size(o,width,height);
    lv_obj_set_style_bg_opa(o,255,0);lv_obj_set_style_bg_color(o,lv_color_hex(color),0);
    return o;
}
static lv_obj_t *picker,*picked,*slots[10],*paste_label;
static double selected,clipboard;
static int copied;
static void choose_action(lv_event_t *event){
    int action=(intptr_t)lv_event_get_user_data(event);
    if(action<10)store_slot(action,selected);
    else if(action==10){clipboard=selected;copied=1;}
    else if(action==11){
        if(!copied)return;
        paste_value(clipboard);refresh();
    }
    lv_obj_add_flag(picker,LV_OBJ_FLAG_HIDDEN);
}
static void choose_number(lv_event_t *event){
    int i=(intptr_t)lv_event_get_user_data(event);
    if(solo)i=6;
    if((i==6 && err) || (i>=3 && i<6 && 5-i>=history_count))return;
    double values[]={t,z,y,history[2],history[1],history[0],x};
    const char *names[]={"T","Z","Y","H3","H2","H1","X"};
    selected=values[i];
    char buf[64];
    snprintf(buf,sizeof buf,"%s    %.15g",names[i],selected);
    lv_label_set_text(picked,buf);
    for(int j=0;j<10;j++){
        double v;
        if(read_slot(j,&v))snprintf(buf,sizeof buf,"M%d    %.10g",j,v);
        else snprintf(buf,sizeof buf,"M%d    Empty",j);
        lv_label_set_text(slots[j],buf);
    }
    if(copied)snprintf(buf,sizeof buf,"Paste\n%.8g",clipboard);
    lv_label_set_text(paste_label,copied?buf:"Paste\nEmpty");
    lv_obj_remove_flag(picker,LV_OBJ_FLAG_HIDDEN);
}
static void number_controls(lv_obj_t *root){
    for(int i=0;i<7;i++){
        int right=i>=3 && i<6;
        int left=right?width/2:10;
        int top=i==6?120:36+(i%3)*28;
        lv_obj_t *area=box(root,left,top,i==6?width-20:width/2-10,i==6?47:28,0);
        lv_obj_set_style_bg_opa(area,LV_OPA_TRANSP,0);
        lv_obj_add_event_cb(area,choose_number,LV_EVENT_CLICKED,(void*)(intptr_t)i);
        if(i<6){
            rows[i]=text(area,"",right?0x91c9ea:0xe99a80,&lv_font_montserrat_14);
            lv_obj_align(rows[i],right?LV_ALIGN_RIGHT_MID:LV_ALIGN_LEFT_MID,right?-12:12,0);
        }
    }
    int cx=width/2,cy=height/2;
    picker=box(root,0,0,width,height,0x191d22);
    picked=text(picker,"",0xffbf58,&lv_font_montserrat_20);
    lv_obj_align(picked,LV_ALIGN_TOP_MID,0,cy-220);
    lv_obj_align(text(picker,"Tap a slot to save or replace its value",0xe4e6ec,&lv_font_montserrat_14),LV_ALIGN_TOP_MID,0,cy-182);
    for(int i=0;i<13;i++){
        int col=i<10?i%2:i-10;
        int left=cx-222+col*(i<10?226:150);
        int top=cy+(i<10?-148+i/2*59:158);
        int bg=i<10?0x304958:i==10?0x285cb0:i==11?0x167666:0x41474f;
        lv_obj_t *btn=box(picker,left,top,i<10?218:144,i<10?52:62,bg);
        lv_obj_set_style_radius(btn,7,0);
        lv_obj_add_event_cb(btn,choose_action,LV_EVENT_CLICKED,(void*)(intptr_t)i);
        lv_obj_t *label=text(btn,i==10?"Copy":i==12?"Cancel":"",0xfff9e9,&lv_font_montserrat_14);
        lv_obj_set_style_text_align(label,LV_TEXT_ALIGN_CENTER,0);
        lv_obj_center(label);
        if(i<10)slots[i]=label;
        if(i==11)paste_label=label;
    }
    lv_obj_add_flag(picker,LV_OBJ_FLAG_HIDDEN);
}
static void controls(lv_obj_t *root){
    lv_obj_t *open=box(root,width-84,4,74,32,0x22272b);
    lv_obj_center(text(open,"SET",0xffbf58,&lv_font_montserrat_14));
    bat=text(root,"",0xffffff,&lv_font_montserrat_20);
    lv_obj_set_pos(bat,20,10);battery(0);
    lv_obj_add_event_cb(open,settings,LV_EVENT_CLICKED,(void*)(intptr_t)-1);
    menu=box(root,0,0,width,height,0x202327);
    lv_obj_align(text(menu,"P4RPN   /   SETTINGS",0xffbf58,&lv_font_montserrat_20),LV_ALIGN_TOP_MID,0,height/2-210);
    heading=text(menu,"Display timeout",0xfff9e9,&lv_font_montserrat_20);
    lv_obj_align(heading,LV_ALIGN_TOP_MID,0,height/2-155);
    const char *names[]={"10 seconds","30 seconds","60 seconds","120 seconds","Rotate","Done"};
    for(int i=0;i<6;i++){
        lv_obj_t *item=box(menu,width/2-210+216*(i%2),height/2-100+i/2*90,204,74,0xb55a32);
        lv_obj_set_style_radius(item,9,0);
        if(i<4)choice[i]=item;
        lv_obj_t *caption=text(item,names[i],0xfff9e9,&lv_font_montserrat_20);
        lv_obj_center(caption);
        if(i==4)rotation_label=caption;
        if(i==5)done=caption;
        lv_obj_add_event_cb(item,settings,LV_EVENT_CLICKED,(void*)(intptr_t)i);
    }
    hand=box(menu,width/2-210,height/2+161,420,62,0x33383e);
    lv_obj_set_style_radius(hand,9,0);
    hand_label=text(hand,"",0xfff9e9,&lv_font_montserrat_20);
    lv_obj_center(hand_label);
    lv_obj_add_event_cb(hand,settings,LV_EVENT_CLICKED,(void*)(intptr_t)6);
    lv_obj_add_flag(menu,LV_OBJ_FLAG_HIDDEN);
    cover=box(root,0,0,width,height,0);
    lv_obj_add_flag(cover,LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(cover,wake,LV_EVENT_CLICKED,NULL);
    lv_display_trigger_activity(NULL);
    lv_timer_create(idle,200,NULL);
}
void panel(int seconds,int turns,bool use_lefty){
    lefty=use_lefty;
    current=next_turn=turns;
    bool wide=turns%2;
    width=wide?800:480;height=wide?480:800;
    delay_s=seconds;
    lv_obj_t *root=lv_screen_active();
    lv_obj_set_style_bg_color(root,lv_color_hex(0x202327),0);
    lv_obj_remove_flag(root,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *glass=lv_obj_create(root);
    lv_obj_remove_style_all(glass);
    lv_obj_set_pos(glass,10,9);lv_obj_set_size(glass,width-20,158);
    lv_obj_set_style_bg_color(glass,lv_color_hex(0x130f10),0);
    lv_obj_set_style_bg_opa(glass,255,0);
    status=text(root,"",0xffbf58,&lv_font_montserrat_14);lv_obj_set_pos(status,110,15);

    led=text(root,"",0xff5036,&lv_font_montserrat_32);
    for(int i=0;i<40;i++){
        if(i==16)continue;
        // Keep calculator key IDs stable; only move their touch slots.
        int slot=key_slot(i);
        const Cap *k=&caps[i];
        lv_obj_t *b=lv_button_create(root);
        if(wide){
            place_wide(b,slot);
            lv_obj_set_size(b,i==15?150:72,68);
        }else{
            lv_obj_set_pos(b,9+slot%5*94,177+slot/5*77);
        lv_obj_set_size(b,i==15?180:86,69);
        }
        lv_obj_set_style_pad_all(b,0,0);
        lv_obj_set_style_radius(b,7,0);
        lv_obj_set_style_shadow_width(b,0,0);
        int digit=(i>=20 && i%5>=1 && i%5<=3 && i!=38);
        int bg=i==10?0xf5af38:i==15?0xff851b:i==19?0xc52832:digit?0x51565a:0x33383e;
        lv_obj_set_style_bg_color(b,lv_color_hex(bg),0);
        lv_obj_set_style_bg_color(b,lv_color_hex(0x90724a),LV_STATE_PRESSED);
        buttons[i]=b;
        if(k->alt){
            gold[i]=text(b,k->gold,0xffc260,&lv_font_montserrat_14);
            lv_obj_align(gold[i],LV_ALIGN_TOP_MID,0,5);
        }
        lv_obj_t *l=text(b,k->label,(i==10 || i==15)?0x181818:0xfff9e9,(wide && (i==34 || i==39))?&lv_font_montserrat_14:(digit || (i>=20 && i%5==0))?&lv_font_montserrat_32:&lv_font_montserrat_20);
        labels[i]=l;
        lv_obj_align(l,LV_ALIGN_CENTER,0,k->alt?9:0);
        lv_obj_add_event_cb(b,tap,LV_EVENT_CLICKED,(void*)(intptr_t)i);
    }
    number_controls(root);controls(root);refresh();
}
