#include "esp_system.h"
#include "bsp/esp-bsp.h"
#include "esp_lv_adapter.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali_scheme.h"
#include "nvs_flash.h"
#include "policy.h"
#include "ui.h"

static nvs_handle_t store;
DisplayPrefs prefs={0,0,100,0,0};
bool save_display(void){
    return store && nvs_set_blob(store,"display",&prefs,sizeof prefs)==ESP_OK && nvs_commit(store)==ESP_OK;
}
static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t cal;

bool save_lefty(bool enabled){
    return store && nvs_set_u8(store,"lefty",enabled)==ESP_OK && nvs_commit(store)==ESP_OK;
}
bool save_timeout(int seconds){
    return store && timeout_valid(seconds) && nvs_set_u8(store,"seconds",seconds)==ESP_OK
        && nvs_commit(store)==ESP_OK;
}
bool light(bool on){
    return (on?bsp_display_brightness_set(prefs.brightness):bsp_display_backlight_off())==ESP_OK;
}
static int sample(void){
    int mv;
    return adc_oneshot_get_calibrated_result(adc,cal,ADC_CHANNEL_4,&mv)==ESP_OK?mv:-1;
}
static void monitor(lv_timer_t *timer){
    (void)timer;
    battery(measure(sample));
}
static void start_adc(void){
    adc_oneshot_unit_init_cfg_t config={.unit_id=ADC_UNIT_1};
    adc_oneshot_chan_cfg_t chan={.atten=ADC_ATTEN_DB_12,.bitwidth=ADC_BITWIDTH_DEFAULT};
    adc_cali_curve_fitting_config_t curve={.unit_id=ADC_UNIT_1,.chan=ADC_CHANNEL_4,
        .atten=chan.atten,.bitwidth=chan.bitwidth};
    if(adc_oneshot_new_unit(&config,&adc)!=ESP_OK ||
       adc_oneshot_config_channel(adc,ADC_CHANNEL_4,&chan)!=ESP_OK ||
       adc_cali_create_scheme_curve_fitting(&curve,&cal)!=ESP_OK)return;
    lv_timer_ready(lv_timer_create(monitor,3000,NULL));
}
static uint8_t turns;
static lv_indev_read_cb_t read_touch;
static void mapped_touch(lv_indev_t *indev,lv_indev_data_t *data){
    read_touch(indev,data);
    data->point=logical(data->point,turns);
}
bool rotate_and_restart(int value){
    if(!store || value<0 || value>3 || nvs_set_u8(store,"turns",value)!=ESP_OK || nvs_commit(store)!=ESP_OK)return false;
    esp_restart();
}
void app_main(void){
    uint8_t seconds=60,lefty=0;
    if(nvs_flash_init()==ESP_OK && nvs_open("p4rpn",NVS_READWRITE,&store)==ESP_OK){
        DisplayPrefs loaded={0};
        size_t len=sizeof loaded;
        if(nvs_get_blob(store,"display",&loaded,&len)==ESP_OK && (len==3 || len==4 || len==sizeof loaded) && loaded.hide_stack<=1 && loaded.grouping<=1 &&
           loaded.lcd<=1 && loaded.comma<=1 && loaded.brightness>=10 && loaded.brightness<=100 && loaded.brightness%5==0)prefs=loaded;
        if(nvs_get_u8(store,"lefty",&lefty)!=ESP_OK || lefty>1)lefty=0;
        if(nvs_get_u8(store,"seconds",&seconds)!=ESP_OK || !timeout_valid(seconds))seconds=60;
        if(nvs_get_u8(store,"turns",&turns)!=ESP_OK || turns>3)turns=0;
    }
    bsp_display_cfg_t cfg={.lv_adapter_cfg=ESP_LV_ADAPTER_DEFAULT_CONFIG(),
        .rotation=90*turns,.tear_avoid_mode=ESP_LV_ADAPTER_TEAR_AVOID_MODE_TRIPLE_PARTIAL};
    if(!bsp_display_start_with_config(&cfg))abort();
    ESP_ERROR_CHECK(esp_lv_adapter_lock(-1));
    lv_indev_t *input=bsp_display_get_input_dev();
    read_touch=lv_indev_get_read_cb(input);
    lv_indev_set_read_cb(input,mapped_touch);
    panel(seconds,turns,lefty);
    start_adc();
    ESP_ERROR_CHECK(bsp_display_brightness_set(prefs.brightness));
    esp_lv_adapter_unlock();
}
