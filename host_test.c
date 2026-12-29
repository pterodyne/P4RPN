#include <stdlib.h>
#include <assert.h>
#include "main/panel.c"
static int requested=-1;
bool rotate_and_restart(int t){requested=t;return true;}
static int saved,lit=1;
bool save_timeout(int s){saved=s;return true;}
bool light(bool on){lit=on;return true;}
static unsigned char pixels[480*800*3];
static void flush(lv_display_t *d,const lv_area_t *area,uint8_t *data){lv_display_flush_ready(d);}
static lv_obj_t *hit(int px,int py){
    lv_point_t at={px,py};lv_obj_update_layout(lv_screen_active());
    return lv_indev_search_obj(lv_screen_active(),&at);
}
static void click(int px,int py){lv_obj_send_event(hit(px,py),LV_EVENT_CLICKED,NULL);}
static void shot(const char *file){
    lv_refr_now(NULL);FILE *f=fopen(file,"wb");assert(f);
    for(unsigned i=0;i<sizeof pixels;i+=3){fputc(pixels[i+2],f);fputc(pixels[i+1],f);fputc(pixels[i],f);}fclose(f);
}
static bool handed;
bool save_lefty(bool value){handed=value;return true;}
int main(int argc,char **argv){
    if(argc>2 || (argc==2 && (argv[1][0]<'0'||argv[1][0]>'3'||argv[1][1])))return 2;
    int turn=argc>1?atoi(argv[1]):0,wide=turn%2;
    lv_init();lv_display_t *d=lv_display_create(wide?800:480,wide?480:800);
    lv_display_set_color_format(d,LV_COLOR_FORMAT_RGB888);
    lv_display_set_buffers(d,pixels,NULL,sizeof pixels,LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(d,flush);
    panel(60,turn,false);battery(0);keys("3=4+5*");refresh();
    assert(lv_color_eq(lv_obj_get_style_bg_color(buttons[15],0),lv_color_hex(0xff851b)));
    assert(lv_color_eq(lv_obj_get_style_bg_color(buttons[19],0),lv_color_hex(0xc52832)));
    shot(wide?"landscape.rgb":"science.rgb");
    int cx=width/2,cy=height/2;
    for(int y0=0;y0<800;y0++)for(int x0=0;x0<480;x0++){
        lv_point_t q=logical((lv_point_t){x0,y0},turn);
        assert(q.x>=0 && q.x<width && q.y>=0 && q.y<height);
        int px[]={q.x,479-q.y,479-q.x,q.y},py[]={q.y,q.x,799-q.y,799-q.x};
        assert(px[turn]==x0 && py[turn]==y0);
    }
    click(width-60,33);assert(!lv_obj_has_flag(menu,LV_OBJ_FLAG_HIDDEN));
    click(cx+80,cy-60);assert(saved==30);if(!wide)shot("settings.rgb");
    for(int i=0;i<4;i++){
        click(cx-100+200*(i%2),cy-60+90*(i/2));assert(saved==times[i]);
        lv_display_trigger_activity(NULL);lv_tick_inc(saved*1000-1);idle(NULL);assert(lit);
        lv_tick_inc(1);idle(NULL);assert(!lit && hit(170,230)==cover);
        click(170,230);assert(lit && saved==times[i]);
        click(cx-100,cy+110);assert(next_turn==(turn+i+1)%4);
    }
    click(cx+100,cy+110);assert(x==35 && requested==-1);
    click(width-60,22);click(cx,cy+188);click(cx+100,cy+110);
    assert(handed && hit(45,wide?208:210)==buttons[wide?20:0]);
    if(wide){assert(hit(348,432)==buttons[15] && hit(445,432)==buttons[39]);shot("lefty.rgb");}
    click(width-60,22);click(cx,cy+188);click(cx+100,cy+110);
    assert(!handed);
    lv_tick_inc(120000);idle(NULL);click(52,210);assert(lit && x==35);
    int row=height-52,tools=wide?row:440;
    assert(hit(width-50,row)==buttons[15] && hit(width-132,row)==buttons[15]);
    keys("C7");click(width-50,row);keys("3");click(125,tools);assert(x==1);
    click(48,tools);assert(page==1);click(48,tools);keys("C1");click(width-132,row);assert(y==1);click(53,279);click(wide?198:238,202);
    assert(page==2 && x==3.785411784);if(!wide)shot("volume.rgb");
    assert(history_count==3 && history[0]==x && history[1]==1 && history[2]==35);
    click(width-50,105);click(cx-140,cy+181);
    assert(x==3.785411784 && y==1);
    click(40,110);click(cx-95,cy-117);
    double v;
    assert(read_slot(0,&v) && v==1 && !read_slot(1,&v));
    click(35,47);click(cx+90,cy-117);
    assert(read_slot(1,&v) && v==0);
    click(width-50,48);assert(selected==35);
    if(!wide)shot("memory.rgb");
    click(cx-95,cy-117);assert(read_slot(0,&v) && v==35);
    click(width-50,77);click(cx-95,cy-117);
    keys("C9R0");assert(x==1 && y==9);
    refresh();click(width-40,135);click(cx,cy+180);assert(x==3.785411784 && y==1);
    keys("C0S3");assert(read_slot(3,&v) && v==0);
    click(width-60,33);click(cx-100,cy+110);click(cx+100,cy+110);assert(requested==(turn+1)%4);
    printf("rotation %d, wake, timeout and conversion OK\n",turn*90);
}
