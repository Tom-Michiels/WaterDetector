#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "driver/gpio.h"
#include "driver/i2s_std.h"
#include "driver/pulse_cnt.h"
#include "driver/usb_serial_jtag.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#if !CONFIG_APP_BUILD_TYPE_PURE_RAM_APP || !CONFIG_IDF_TARGET_ESP32S3
#error Only for ESP32-S3, built as a RAM application.
#endif
#define BCLK GPIO_NUM_4
#define WS GPIO_NUM_5
#define DIN GPIO_NUM_6
#define KEY GPIO_NUM_7
#define GREEN GPIO_NUM_8
#define RED GPIO_NUM_9
#define FS 16000
#define OK ESP_ERROR_CHECK
static i2s_chan_handle_t tx;
static pcnt_unit_handle_t pc[3];
static QueueHandle_t sound;
extern const uint8_t voice[] asm("_binary_stem_pcm_start");
extern const uint8_t voice_end[] asm("_binary_stem_pcm_end");
static unsigned presses, releases, mismatches;
static int green=1,red=1;
static int64_t now_ms(void) {return esp_timer_get_time()/1000;}
static void report(const char *fmt,...) {
 char buf[192];va_list ap;va_start(ap,fmt);
 int n=snprintf(buf,sizeof buf,"DIAG %lu ",(unsigned long)now_ms());
 vsnprintf(buf+n,sizeof(buf)-n-2,fmt,ap);va_end(ap);
 strcat(buf,"\r\n");
 usb_serial_jtag_write_bytes(buf,strlen(buf),pdMS_TO_TICKS(10));
}
static void lamps(int g,int r,bool force) {
 if(!force && g==green && r==red) return;
 green=g;red=r;
 OK(gpio_set_level(GREEN,g));OK(gpio_set_level(RED,r));
 vTaskDelay(pdMS_TO_TICKS(2));
 int gr=gpio_get_level(GREEN), rr=gpio_get_level(RED);
 if(gr!=g || rr!=r)++mismatches;
 report("LED green=%s red=%s read_GPIO8=%d read_GPIO9=%d mismatches=%u",g?"off":"on",r?"off":"on",gr,rr,mismatches);
}
static void counter(int i,int pin) {
 pcnt_unit_config_t unit={.low_limit=-32000,.high_limit=32000};
 pcnt_chan_config_t opt={.edge_gpio_num=pin,.level_gpio_num=-1};
 pcnt_channel_handle_t chan;
 OK(pcnt_new_unit(&unit,&pc[i]));
 OK(pcnt_new_channel(pc[i],&opt,&chan));
 OK(pcnt_channel_set_edge_action(chan,PCNT_CHANNEL_EDGE_ACTION_INCREASE,PCNT_CHANNEL_EDGE_ACTION_HOLD));
 OK(gpio_pullup_dis(pin));OK(pcnt_unit_enable(pc[i]));OK(pcnt_unit_start(pc[i]));
}
static void measure(void) {
 int start[3],count[3];
 for(int i=0;i<3;i++) OK(pcnt_unit_get_count(pc[i],&start[i]));
 int64_t at=esp_timer_get_time();
 vTaskDelay(pdMS_TO_TICKS(25));
 int dt=(int)(esp_timer_get_time()-at);
 for(int i=0;i<3;i++){
  OK(pcnt_unit_get_count(pc[i],&count[i]));count[i]-=start[i];
  if(count[i]<0)count[i]+=32000;
 }
 report("I2S GPIO4_BCLK_Hz=%ld GPIO5_WS_Hz=%ld GPIO6_data_rises=%d window_us=%d",
 (long)((int64_t)count[0]*1000000/dt),(long)((int64_t)count[1]*1000000/dt),count[2],dt);
}
static int16_t test_tone(unsigned n) {
 // Two soft tones, with a 10 ms fade at each end.
 static const int16_t sine[32]={0,195,383,556,707,831,924,981,1000,981,924,831,707,556,383,195,0,-195,-383,-556,-707,-831,-924,-981,-1000,-981,-924,-831,-707,-556,-383,-195};
 unsigned i=n%6400; if(i>=4800)return 0;
 int env=i<160?i:(i>4640?4800-i:160);
 return sine[((n<6400?2:3)*i/2)%32]*env/160;
}
static void audio_task(void *arg) {
 int16_t block[256*2]; uint8_t cmd;
 for(;;){
  if(xQueueReceive(sound,&cmd,portMAX_DELAY)!=pdTRUE)continue;
  const bool talk=cmd=='v';
  unsigned total=talk?(unsigned)(voice_end-voice)/2:12800;
  report("PLAY %s frames=%u",talk?"00_normaal":"2tones",total);
  unsigned pos=0, next=3072;
  while(pos<total){
   unsigned n=total-pos; if(n>256)n=256;
   for(unsigned k=0;k<n;k++){
    int16_t sample;
    if(talk){memcpy(&sample,voice+2*(pos+k),2);sample=(int32_t)sample*18/100;}
    else sample=test_tone(pos+k);
    block[2*k]=block[2*k+1]=sample;
   }
   size_t nb=0;
   esp_err_t err=i2s_channel_write(tx,block,n*4,&nb,400);
   if(err!=ESP_OK||nb!=n*4){report("I2S_WRITE_FAIL rc=%d bytes=%u",(int)err,(unsigned)nb);break;}
   pos+=n;
   if(pos==next){measure();next+=talk?12288:6144;}
  }
  vTaskDelay(pdMS_TO_TICKS(60));report("DONE %s sent_frames=%u/%u",talk?"00_normaal":"2tones",pos,total);
 }
}
static void play(uint8_t cmd){xQueueOverwrite(sound,&cmd);}
void app_main(void) {
 usb_serial_jtag_driver_config_t usb={.rx_buffer_size=256,.tx_buffer_size=2048};
 OK(usb_serial_jtag_driver_install(&usb));
 report("START gateway RAM; active low 8/9, button 7, I2S 4/5/6");
 const gpio_config_t key={.pin_bit_mask=1ULL<<KEY,.mode=GPIO_MODE_INPUT,.pull_up_en=GPIO_PULLUP_ENABLE};
 OK(gpio_config(&key));
 const gpio_config_t led={.pin_bit_mask=(1ULL<<GREEN)|(1ULL<<RED),.mode=GPIO_MODE_INPUT_OUTPUT};
 OK(gpio_set_level(GREEN,1));OK(gpio_set_level(RED,1));OK(gpio_config(&led));
 OK(gpio_set_drive_capability(GREEN,GPIO_DRIVE_CAP_0));OK(gpio_set_drive_capability(RED,GPIO_DRIVE_CAP_0));
 lamps(1,1,true);
 i2s_chan_config_t ch=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
 ch.auto_clear_after_cb=true;ch.dma_frame_num=128;ch.dma_desc_num=8;
 OK(i2s_new_channel(&ch,&tx,NULL));
 i2s_std_config_t std={
 .clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(FS),
 .slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO),
 .gpio_cfg={.mclk=I2S_GPIO_UNUSED,.bclk=BCLK,.ws=WS,.dout=DIN,.din=I2S_GPIO_UNUSED}};
 OK(i2s_channel_init_std_mode(tx,&std));
 counter(0,BCLK);counter(1,WS);counter(2,DIN);
 OK(i2s_channel_enable(tx));
 sound=xQueueCreate(1,sizeof(uint8_t));configASSERT(sound);
 BaseType_t created=xTaskCreate(audio_task,"sound",5120,NULL,5,NULL);configASSERT(created==pdPASS);
 vTaskDelay(pdMS_TO_TICKS(60));measure();
 int stable=gpio_get_level(KEY),raw=stable;
 int64_t changed=now_ms(),next=0,cycle=-1,manual_end=0;
 for(;;){
  int64_t t=now_ms();
  uint8_t c=0;
  if(usb_serial_jtag_read_bytes(&c,1,0)==1) {
   if(c=='?' || c=='s')next=0;
   if(c=='t'){cycle=t;play('t');}
   if(c=='v')play('v');
   if(c=='g'||c=='r'||c=='0'){cycle=-1;lamps(c!='g',c!='r',true);manual_end=t+8000;}
  }
  int level=gpio_get_level(KEY);
  if(level!=raw){raw=level; changed=t;}
  if(raw!=stable && t-changed>=40){
   stable=raw;
   if(!stable){presses++;report("BUTTON DOWN GPIO7=0 count=%u",presses);cycle=t;play('v');}
   else{releases++;report("BUTTON UP GPIO7=1 count=%u",releases);}
  }
  if(cycle>=0){
   int ms=t-cycle;
   if(ms<2000)lamps(0,1,false);
   else if(ms<5000)lamps(1,((ms-2000)%1000>=500),false);
   else{lamps(1,1,false);cycle=-1;report("CYCLE_DONE");}
  }else if(t>=manual_end)lamps(1,1,false);
  if(t>=next){
   report("READY GPIO7=%d presses=%u releases=%u mismatch=%u",stable,presses,releases,mismatches);
   next=t+5000;
  }
  vTaskDelay(pdMS_TO_TICKS(5));
 }
}
