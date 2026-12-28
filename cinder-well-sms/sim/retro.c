/* minimal libretro host: retro core.so rom region script-of-"frames:buttons" out_prefix  (prints RAM watch) */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "/tmp/gpgx/libretro/libretro-common/include/libretro.h"
static const char*region;static unsigned fmt=0;static int pad;static unsigned char*img;static int iw,ih;static long samples;
static void lg(enum retro_log_level l,const char*f,...){}
static bool env(unsigned c,void*d){switch(c&0xffff){
 case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:fmt=*(unsigned*)d;return true;
 case RETRO_ENVIRONMENT_GET_VARIABLE:{struct retro_variable*v=d;v->value=0;if(!strcmp(v->key,"genesis_plus_gx_region_detect"))v->value=!strcmp(region,"pal")?"pal":"ntsc-u";
   if(!strcmp(v->key,"gearsystem_region"))v->value=!strcmp(region,"pal")?"Master System Export":"Auto";if(!strcmp(v->key,"gearsystem_timing"))v->value=!strcmp(region,"pal")?"PAL (50 Hz)":"NTSC (60 Hz)";
   if(!strcmp(v->key,"gearsystem_mapper"))v->value="SEGA";return v->value!=0;}
 case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:*(bool*)d=false;return true;
 case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:*(const char**)d="/tmp";return true;
 case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:((struct retro_log_callback*)d)->log=lg;return true;}
 return false;}
static void video(const void*d,unsigned w,unsigned h,size_t p){if(!d)return;iw=w;ih=h;img=realloc(img,w*h*3);for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){const unsigned char*r=(const unsigned char*)d+y*p;unsigned char*o=img+(y*w+x)*3;
 if(fmt==1){unsigned c=((unsigned*)r)[x];o[0]=c>>16;o[1]=c>>8;o[2]=c;}else{unsigned c=((unsigned short*)r)[x];if(fmt==2){o[0]=(c>>11)*255/31;o[1]=((c>>5)&63)*255/63;o[2]=(c&31)*255/31;}else{o[0]=(c>>10&31)*255/31;o[1]=((c>>5)&31)*255/31;o[2]=(c&31)*255/31;}}}}
static void poll(void){}static short in(unsigned p,unsigned d,unsigned i,unsigned id){if(p)return 0;if(id==RETRO_DEVICE_ID_JOYPAD_MASK)return pad;return pad>>id&1;}
static void a1(int16_t l,int16_t r){samples++;}static size_t a2(const int16_t*d,size_t n){samples+=n;return n;}
#define S(n) __typeof__(n)*p_##n=dlsym(h,#n)
int main(int c,char**v){void*h=dlopen(v[1],RTLD_NOW);if(!h){puts(dlerror());return 1;}region=v[3];
 S(retro_set_environment);S(retro_set_video_refresh);S(retro_set_input_poll);S(retro_set_input_state);S(retro_set_audio_sample);S(retro_set_audio_sample_batch);S(retro_init);S(retro_load_game);S(retro_run);S(retro_get_memory_data);S(retro_get_memory_size);S(retro_get_system_av_info);
 p_retro_set_environment(env);p_retro_set_video_refresh(video);p_retro_set_input_poll(poll);p_retro_set_input_state(in);p_retro_set_audio_sample(a1);p_retro_set_audio_sample_batch(a2);p_retro_init();
 FILE*f=fopen(v[2],"rb");fseek(f,0,2);long n=ftell(f);rewind(f);void*d=malloc(n);fread(d,1,n,f);struct retro_game_info g={v[2],d,n,0};if(!p_retro_load_game(&g)){puts("load failed");return 1;}
 struct retro_system_av_info av;p_retro_get_system_av_info(&av);printf("fps %.2f\n",av.timing.fps);
 FILE*s=fopen(v[4],"r");char l[200];long fr=0;while(fgets(l,200,s)){char cmd[20],a[80]="";int k=0;sscanf(l,"%19s %79s %d",cmd,a,&k);
  if(!strcmp(cmd,"run")){for(int i=0;i<atoi(a);i++,fr++)p_retro_run();}
  else if(!strcmp(cmd,"key")){int b=!strcmp(a,"1")?RETRO_DEVICE_ID_JOYPAD_B:!strcmp(a,"2")?RETRO_DEVICE_ID_JOYPAD_A:!strcmp(a,"up")?4:!strcmp(a,"down")?5:!strcmp(a,"left")?6:7;pad=1<<b;for(int i=0;i<4;i++,fr++)p_retro_run();pad=0;}
  else if(!strcmp(cmd,"shot")){char fn[300];sprintf(fn,"%s%s.ppm",v[5],a);FILE*o=fopen(fn,"wb");fprintf(o,"P6\n%d %d\n255\n",iw,ih);fwrite(img,1,iw*ih*3,o);fclose(o);}
  else if(!strcmp(cmd,"mash")){unsigned char*m=p_retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);unsigned ad=strtol(a,0,16)&0x1fff;int i=0;while(m[ad]!=k&&i<6000){{int q=i/30;pad=(i%30)<4?((q*7+q/5)%10<7?1:(q&1)?16:32):0;}p_retro_run();i++;fr++;}pad=0;printf("%ld mash %s==%d %s\n",fr,a,k,i<6000?"ok":"TIMEOUT");}
  else {unsigned char*m=p_retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);unsigned ad=strtol(a,0,16)&0x1fff;if(!m){puts("no ram");continue;}
   if(!strcmp(cmd,"poke"))m[ad]=k;else if(!strcmp(cmd,"print"))printf("%ld %s = %d\n",fr,l[0]?strtok(l+6+strlen(a)+1,"\n"):"",m[ad]|m[ad+1]<<8);
   else if(!strcmp(cmd,"until")){int i=0;while(m[ad]!=k&&i<2000){p_retro_run();i++;fr++;}printf("%ld until %s==%d %s\n",fr,a,k,i<2000?"ok":"TIMEOUT");}}}
 return 0;}
