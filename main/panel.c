#include "ui.h"
#include "policy.h"
#include "calc.h"
#include <stdio.h>
#include "lcd.h"
static int millivolts;
#include <string.h>
// Format only the final numeric field; never alter entry, register IDs or exponents.
static char *format_number(char *s,size_t capacity){
    char *start=s;
    for(char *p=s;*p;p++)if(*p==' ' || *p=='\n')start=p+1;
    if(*start=='-' || *start=='+')start++;
    size_t digits=strspn(start,"0123456789");
    if(prefs.comma && start[digits]=='.')start[digits]=',';
    if(!prefs.grouping || digits<4 || strlen(s)+(digits-1)/3>=capacity)return s;
    for(size_t pos=digits;pos>3;){
        pos-=3;
        memmove(start+pos+1,start+pos,strlen(start+pos)+1);
        start[pos]=prefs.comma?'.':',';
    }
    return s;
}
#define localize(array) format_number((array),sizeof(array))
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
    if(page)snprintf(s,sizeof s,"%s %d/11 %s%s%s",title(),page,
        src<0?"FROM?":unit(src),src<0?"":" > ",src<0?"":dst<0?"TO?":unit(dst));
    bool second_line=page || (width<height && (pending || shift));
    lv_obj_set_pos(status,second_line?22:179,second_line?45:17);
    lv_label_set_text(status,s);
    lv_label_set_text(labels[37],prefs.comma?",":".");
    battery(millivolts);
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
        lv_obj_set_style_text_font(rows[i],prefs.lcd?&faces[0].font:&lv_font_montserrat_14,0);
        lv_label_set_text(rows[i],(solo || prefs.hide_stack)?"":localize(s));
        int age=2-i;
        lv_obj_t *row=rows[i+3],*area=lv_obj_get_parent(row);
        if(solo || age>=history_count){lv_obj_add_flag(area,LV_OBJ_FLAG_HIDDEN);continue;}
        lv_obj_remove_flag(area,LV_OBJ_FLAG_HIDDEN);
        snprintf(s,sizeof s,"%.10g",history[age]);
        lv_obj_set_style_text_font(row,prefs.lcd?&faces[1].font:&lv_font_montserrat_20,0);
        lv_label_set_text(row,localize(s));
    }
    if(entry[0])snprintf(s,sizeof s,"%s",entry);
    else snprintf(s,sizeof s,"%.10g",x);
    lv_obj_set_style_text_font(led,prefs.lcd&&!err?&faces[2].font:&lv_font_montserrat_32,0);
    lv_label_set_text(led,err?"Error":localize(s));
    lv_obj_align(led,LV_ALIGN_TOP_RIGHT,-22,solo?75:119);
}
static void tap(lv_event_t *e){press((int)(intptr_t)lv_event_get_user_data(e));refresh();}
static lv_obj_t *bat,*menu,*cover,*choice[4],*heading;
static int delay_s;
static const int times[]={10,30,60,120};
void battery(int mv){
    char buf[16]="--.--V";
    millivolts=mv;
    if(mv)snprintf(buf,sizeof buf,"%.2fV",mv/1000.0);
    lv_label_set_text(bat,localize(buf));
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
    const char *names[]={"T","Z","Y","History","History","History","X"};
    selected=values[i];
    char buf[64];
    snprintf(buf,sizeof buf,"%s    %.15g",names[i],selected);
    lv_label_set_text(picked,localize(buf));
    for(int j=0;j<10;j++){
        double v;
        if(read_slot(j,&v))snprintf(buf,sizeof buf,"M%d    %.10g",j,v);
        else snprintf(buf,sizeof buf,"M%d    Empty",j);
        lv_label_set_text(slots[j],localize(buf));
    }
    if(copied)snprintf(buf,sizeof buf,"Paste\n%.8g",clipboard);
    lv_label_set_text(paste_label,copied?localize(buf):"Paste\nEmpty");
    lv_obj_remove_flag(picker,LV_OBJ_FLAG_HIDDEN);
}
static void number_controls(lv_obj_t *root){
    lv_obj_add_flag(led,LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(led,choose_number,LV_EVENT_CLICKED,(void*)(intptr_t)6);
    for(int i=0;i<3;i++){
        rows[i]=text(root,"",0xe99a80,&lv_font_montserrat_14);
        lv_obj_set_pos(rows[i],22,65+i*19);
        lv_obj_t *area=box(root,width-234,11+i*37,217,33,0x2b191c);
        lv_obj_set_style_radius(area,6,0);
        lv_obj_add_event_cb(area,choose_number,LV_EVENT_CLICKED,(void*)(intptr_t)(i+3));
        rows[i+3]=text(area,"",0xdb5851,&lv_font_montserrat_20);
        lv_obj_align(rows[i+3],LV_ALIGN_RIGHT_MID,-8,0);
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
static lv_obj_t *display_page,*options[4],*slider,*percent,*notice;
static lv_obj_t *group_btn,*group_text,*stack_btn,*stack_text;
static void show_prefs(void){
    lv_label_set_text(stack_text,prefs.hide_stack?"T Z Y:  OFF":"T Z Y:  ON");
    lv_obj_set_style_bg_color(stack_btn,lv_color_hex(prefs.hide_stack?0x33383e:0x167666),0);
    lv_label_set_text(group_text,prefs.grouping?
        (prefs.comma?"Thousands ON  1.234,56":"Thousands ON  1,234.56"):
        (prefs.comma?"Thousands OFF  1234,56":"Thousands OFF  1234.56"));
    lv_obj_set_style_bg_color(group_btn,lv_color_hex(prefs.grouping?0x167666:0x33383e),0);
    for(int i=0;i<4;i++){
        int active=(i%2)==(i<2?prefs.lcd:prefs.comma);
        lv_obj_set_style_bg_color(options[i],lv_color_hex(active?0x167666:0x33383e),0);
    }
    char s[30];snprintf(s,sizeof s,"Brightness   %u%%",(unsigned)prefs.brightness);
    lv_label_set_text(percent,s);
}
static void display_action(lv_event_t *e){
    int i=(intptr_t)lv_event_get_user_data(e);
    if(i==-1 && current!=next_turn){lv_label_set_text(heading,"Apply or undo rotation first");return;}
    if(i==-1){lv_obj_remove_flag(display_page,LV_OBJ_FLAG_HIDDEN);show_prefs();return;}
    if(i==4){lv_obj_add_flag(display_page,LV_OBJ_FLAG_HIDDEN);return;}
    if(i==5){
        prefs.brightness=5*lv_slider_get_value(slider);
        if(!light(true))lv_label_set_text(notice,"Backlight error");
        show_prefs();
        if(lv_event_get_code(e)!=LV_EVENT_RELEASED)return;
    }else{
        if(i==7)prefs.hide_stack=!prefs.hide_stack;
        else if(i==6)prefs.grouping=!prefs.grouping;
        else if(i<2)prefs.lcd=i;
        else prefs.comma=i-2;
        show_prefs();refresh();
    }
    if(!save_display())lv_label_set_text(notice,"Session only - not saved");
}
static void display_button(lv_obj_t *parent,int id,int x0,int y0,const char *name){
    lv_obj_t *btn=box(parent,x0,y0,204,54,(id<0 || id==4)?0x33383e:0x167666);
    lv_obj_set_style_radius(btn,8,0);
    lv_obj_center(text(btn,name,0xfff9e9,&lv_font_montserrat_20));
    lv_obj_add_event_cb(btn,display_action,LV_EVENT_CLICKED,(void*)(intptr_t)id);
    if(id>=0 && id<4)options[id]=btn;
}
static void display_controls(void){
    int cx=width/2,cy=height/2;
    display_button(menu,-1,cx+6,cy-223,"Display");
    display_page=box(menu,0,0,width,height,0x202327);
    display_button(display_page,4,cx-210,cy-223,"General");
    lv_obj_t *tab=box(display_page,cx+6,cy-223,204,54,0x167666);
    lv_obj_set_style_radius(tab,8,0);
    lv_obj_center(text(tab,"Display",0xfff9e9,&lv_font_montserrat_20));
    const char *names[]={"Standard","LCD","Point   1.25","Comma   1,25"};
    for(int i=0;i<4;i++)display_button(display_page,i,cx-210+216*(i%2),cy-122+100*(i/2),names[i]);
    lv_obj_align(text(display_page,"Number font",0xffbf58,&lv_font_montserrat_20),LV_ALIGN_TOP_MID,0,cy-155);
    lv_obj_align(text(display_page,"Decimal mark",0xffbf58,&lv_font_montserrat_20),LV_ALIGN_TOP_MID,0,cy-55);
    group_btn=box(display_page,cx-210,cy+40,204,48,0x33383e);
    lv_obj_set_style_radius(group_btn,8,0);
    group_text=text(group_btn,"",0xfff9e9,&lv_font_montserrat_14);
    lv_obj_center(group_text);
    lv_obj_add_event_cb(group_btn,display_action,LV_EVENT_CLICKED,(void*)(intptr_t)6);
    stack_btn=box(display_page,cx+6,cy+40,204,48,0x33383e);
    lv_obj_set_style_radius(stack_btn,8,0);
    stack_text=text(stack_btn,"",0xfff9e9,&lv_font_montserrat_20);
    lv_obj_center(stack_text);
    lv_obj_add_event_cb(stack_btn,display_action,LV_EVENT_CLICKED,(void*)(intptr_t)7);
    percent=text(display_page,"",0xffbf58,&lv_font_montserrat_20);
    lv_obj_align(percent,LV_ALIGN_TOP_MID,0,cy+92);
    slider=lv_slider_create(display_page);
    lv_obj_set_size(slider,380,18);lv_obj_center(slider);lv_obj_set_y(slider,140);
    lv_slider_set_range(slider,2,20);lv_slider_set_value(slider,prefs.brightness/5,LV_ANIM_OFF);
    lv_obj_set_style_bg_color(slider,lv_color_hex(0xff851b),LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider,lv_color_hex(0xff851b),LV_PART_KNOB);
    lv_obj_add_event_cb(slider,display_action,LV_EVENT_VALUE_CHANGED,(void*)(intptr_t)5);
    lv_obj_add_event_cb(slider,display_action,LV_EVENT_RELEASED,(void*)(intptr_t)5);
    notice=text(display_page,"",0xffbf58,&lv_font_montserrat_14);
    lv_obj_align(notice,LV_ALIGN_TOP_MID,0,cy+151);
    lv_obj_t *finish=box(display_page,cx-102,cy+176,204,49,0xb55a32);
    lv_obj_set_style_radius(finish,8,0);
    lv_obj_t *caption=text(finish,"Done",0xfff9e9,&lv_font_montserrat_20);
    lv_obj_center(caption);
    lv_obj_add_event_cb(finish,display_action,LV_EVENT_CLICKED,(void*)(intptr_t)4);
    lv_obj_add_event_cb(finish,settings,LV_EVENT_CLICKED,(void*)(intptr_t)5);
    lv_obj_add_flag(display_page,LV_OBJ_FLAG_HIDDEN);
}
static void controls(lv_obj_t *root){
    lv_obj_t *open=box(root,96,9,74,34,0x22272b);
    lv_obj_center(text(open,"SET",0xffbf58,&lv_font_montserrat_14));
    bat=text(root,"",0xffffff,&lv_font_montserrat_20);
    lv_obj_set_pos(bat,20,10);battery(0);
    lv_obj_add_event_cb(open,settings,LV_EVENT_CLICKED,(void*)(intptr_t)-1);
    menu=box(root,0,0,width,height,0x202327);
    lv_obj_t *tab=box(menu,width/2-210,height/2-223,204,54,0x167666);
    lv_obj_set_style_radius(tab,8,0);
    lv_obj_center(text(tab,"General",0xfff9e9,&lv_font_montserrat_20));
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
    display_controls();
    cover=box(root,0,0,width,height,0);
    lv_obj_add_flag(cover,LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(cover,wake,LV_EVENT_CLICKED,NULL);
    lv_display_trigger_activity(NULL);
    lv_timer_create(idle,200,NULL);
}
void panel(int seconds,int turns,bool use_lefty){
    build_face(&faces[0],14,&lv_font_montserrat_14);
    build_face(&faces[1],22,&lv_font_montserrat_20);
    build_face(&faces[2],32,&lv_font_montserrat_32);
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
    lv_obj_remove_flag(glass,LV_OBJ_FLAG_CLICKABLE);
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
