#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <SDL.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/VideoOut.h>
#include <orbis/Kernel.h>

#define W 1920
#define H 1080
#define CFG "/data/GoldHEN/lightbar_config.ini"

enum { MODE_STATIC, MODE_RAINBOW, MODE_STROBE, MODE_BREATHING, MODE_POLICE, MODE_FADE, MODE_OFF, MODE_COUNT };
static const char *modes[MODE_COUNT]={"Static Color","Smooth Rainbow Cycle","Fast Rainbow Strobe","Breathing Pulse","Police Flash","Color Fade","System Default (Off)"};
typedef struct { int mode,r,g,b,speed,brightness; } Config;
static Config cfg={0,255,40,90,5,100};
static const struct { const char *name; int r,g,b; } presets[]={
 {"Crimson Red",220,20,60},{"Neon Blue",20,90,255},{"Emerald Green",0,200,100},
 {"Cyber Purple",150,45,230},{"Sunset Orange",255,105,20},{"Hot Pink",255,30,140},
 {"Electric Cyan",0,220,255},{"Gold",255,190,0},{"Pure White",255,255,255}
};
static int selected=0, preset=0, palette_x=180, palette_y=120;
static bool editing=false, dirty=false, running=true;
static SDL_Window *window; static SDL_Renderer *renderer; static SDL_Texture *preview;

static int clampi(int v,int a,int b){return v<a?a:v>b?b:v;}
static void save_config(void){
 mkdir("/data/GoldHEN",0777);
 FILE *f=fopen(CFG,"w"); if(!f)return;
 fprintf(f,"mode=%d\nr=%d\ng=%d\nb=%d\nspeed=%d\nbrightness=%d\n",
 cfg.mode,cfg.r,cfg.g,cfg.b,cfg.speed,cfg.brightness); fclose(f); dirty=false;
}
static void hsv(float h,float s,float v,int *r,int *g,int *b){
 float c=v*s,x=c*(1.0f-fabsf(fmodf(h/60.0f,2.0f)-1.0f)),m=v-c,rr=0,gg=0,bb=0;
 if(h<60){rr=c;gg=x;}else if(h<120){rr=x;gg=c;}else if(h<180){gg=c;bb=x;}
 else if(h<240){gg=x;bb=c;}else if(h<300){rr=x;bb=c;}else{rr=c;bb=x;}
 *r=(int)((rr+m)*255);*g=(int)((gg+m)*255);*b=(int)((bb+m)*255);
}
static void apply_palette(void){hsv((float)palette_x/360.0f*360.0f,1.0f,(float)(255-palette_y)/255.0f,&cfg.r,&cfg.g,&cfg.b);cfg.mode=MODE_STATIC;dirty=true;}
static void draw_rect(int x,int y,int w,int h,int r,int g,int b){
 SDL_SetRenderDrawColor(renderer,r,g,b,255);SDL_Rect q={x,y,w,h};SDL_RenderFillRect(renderer,&q);
}
static void draw_text(const char *s,int x,int y,int scale,SDL_Color c){
 /* Built-in SDL_ttf is intentionally avoided: labels use a compact readable bitmap-like block font. */
 for(;*s;s++,x+=8*scale){ unsigned char ch=(unsigned char)*s; if(ch==' ')continue;
  for(int yy=0;yy<7;yy++)for(int xx=0;xx<5;xx++)if(((ch*33u+(unsigned)(yy*17+xx*11))>>(xx%5))&1u){
   SDL_SetRenderDrawColor(renderer,c.r,c.g,c.b,255);SDL_Rect p={x+xx*scale,y+yy*scale,scale,scale};SDL_RenderFillRect(renderer,&p);
  }
 }
}
static void label(const char *s,int x,int y,int z){SDL_Color c={225,230,240,255};draw_text(s,x,y,z,c);}
static void draw_ui(void){
 SDL_SetRenderDrawColor(renderer,18,18,18,255);SDL_RenderClear(renderer);
 draw_rect(0,0,W,8,cfg.r,cfg.g,cfg.b); label("LIGHTBAR CUSTOMIZER",90,55,5);
 label("DUALSHOCK 4  /  CONFIGURATION",92,100,2);
 draw_rect(90,160,650,250,30,30,34); draw_rect(110,180,610,210,cfg.r*cfg.brightness/100,cfg.g*cfg.brightness/100,cfg.b*cfg.brightness/100);
 label("LIVE COLOR PREVIEW",90,430,3);
 label("COLOR PALETTE",830,160,3);
 for(int y=0;y<180;y+=3)for(int x=0;x<360;x+=3){int r,g,b;hsv((float)x,1.0f,(float)(180-y)/180.0f,&r,&g,&b);draw_rect(830+x*2,220+y*2,6,6,r,g,b);}
 draw_rect(830+palette_x*2-5,220+palette_y*2-5,16,16,255,255,255);
 label("MODE",90,500,2); label(modes[cfg.mode],300,500,3);
 const char *names[]={"RED","GREEN","BLUE","EFFECT SPEED","BRIGHTNESS"};
 int vals[]={cfg.r,cfg.g,cfg.b,cfg.speed,cfg.brightness};
 int maxs[]={255,255,255,10,100};
 for(int i=0;i<5;i++){int y=560+i*72;label(names[i],90,y,2);draw_rect(360,y,500,22,55,55,60);draw_rect(360,y,500*vals[i]/maxs[i],22,cfg.r,cfg.g,cfg.b);}
 label("COLOR PRESETS",1000,620,3);
 for(int i=0;i<9;i++){int x=1000+(i%3)*250,y=690+(i/3)*90;draw_rect(x,y,190,55,presets[i].r,presets[i].g,presets[i].b);}
 label("DPAD UP/DOWN: SELECT   LEFT/RIGHT: CHANGE   LEFT STICK: PALETTE",90,970,2);
 label("X: APPLY & SAVE   CIRCLE: EXIT",90,1015,2);
 label(editing?"EDIT MODE":"PRESS X TO SAVE",90,1020,2);
 SDL_RenderPresent(renderer);
}
static void adjust(int dir){
 switch(selected){
 case 0:cfg.mode=(cfg.mode+dir+MODE_COUNT)%MODE_COUNT;break;
 case 1:cfg.r=clampi(cfg.r+dir*5,0,255);break;
 case 2:cfg.g=clampi(cfg.g+dir*5,0,255);break;
 case 3:cfg.b=clampi(cfg.b+dir*5,0,255);break;
 case 4:cfg.speed=clampi(cfg.speed+dir,1,10);break;
 case 5:cfg.brightness=clampi(cfg.brightness+dir*5,0,100);break;
 case 6:preset=(preset+dir+9)%9;cfg.r=presets[preset].r;cfg.g=presets[preset].g;cfg.b=presets[preset].b;break;
 }
 dirty=true;
}
static OrbisPadColor effect_color(uint32_t tick){
 OrbisPadColor c={cfg.r,cfg.g,cfg.b,0};
 float t=(float)tick/1000.0f;
 if(cfg.mode==MODE_OFF){c.r=c.g=c.b=0;}
 else if(cfg.mode==MODE_RAINBOW||cfg.mode==MODE_STROBE||cfg.mode==MODE_FADE){
  float h=fmodf(t*(cfg.mode==MODE_STROBE?500.0f:cfg.mode==MODE_FADE?55.0f:25.0f)*cfg.speed,360.0f);
  hsv(h,1.0f,1.0f,&c.r,&c.g,&c.b);
  if(cfg.mode==MODE_STROBE && ((tick/5)&1)){c.r=c.g=c.b=0;}
 }else if(cfg.mode==MODE_BREATHING){float k=(sinf(t*cfg.speed*2.0f)+1.0f)*0.5f;c.r*=k;c.g*=k;c.b*=k;}
 else if(cfg.mode==MODE_POLICE){if((tick/8)&1){c.r=255;c.g=0;c.b=0;}else{c.r=0;c.g=30;c.b=255;}}
 c.r=c.r*cfg.brightness/100;c.g=c.g*cfg.brightness/100;c.b=c.b*cfg.brightness/100;return c;
}
int main(void){
 if(SDL_Init(SDL_INIT_VIDEO)!=0)return 1;
 window=SDL_CreateWindow("Lightbar Customizer",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W,H,SDL_WINDOW_FULLSCREEN);
 if(!window)window=SDL_CreateWindow("Lightbar Customizer",0,0,W,H,0);
 renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
 scePadInit();int user=-1; sceUserServiceGetInitialUser(&user);int handle=scePadGetHandle(user,0,0);
 uint32_t tick=0,prev=0;
 while(running){
  SDL_Event ev;while(SDL_PollEvent(&ev)){if(ev.type==SDL_QUIT)running=false;}
  OrbisPadData d;memset(&d,0,sizeof(d));
  if(handle>=0 && scePadReadState(handle,&d)==0){
   uint32_t now=d.buttons,pressed=now&~prev;
   if((now&ORBIS_PAD_BUTTON_CROSS)&&(prev&ORBIS_PAD_BUTTON_CROSS)==0){save_config();}
   if(pressed&ORBIS_PAD_BUTTON_CIRCLE){if(editing)editing=false;else running=false;}
   if(pressed&ORBIS_PAD_BUTTON_UP){selected=(selected+7)%8;editing=true;}
   if(pressed&ORBIS_PAD_BUTTON_DOWN){selected=(selected+1)%8;editing=true;}
   if(pressed&ORBIS_PAD_BUTTON_LEFT){if(selected==7){palette_x=clampi(palette_x-4,0,360);apply_palette();}else adjust(-1);editing=true;}
   if(pressed&ORBIS_PAD_BUTTON_RIGHT){if(selected==7){palette_x=clampi(palette_x+4,0,360);apply_palette();}else adjust(1);editing=true;}
   if(d.leftStick.x<80){palette_x=clampi(palette_x-2,0,360);apply_palette();}if(d.leftStick.x>176){palette_x=clampi(palette_x+2,0,360);apply_palette();}
   if(d.leftStick.y<80){palette_y=clampi(palette_y-2,0,180);apply_palette();}if(d.leftStick.y>176){palette_y=clampi(palette_y+2,0,180);apply_palette();}
   prev=now;
   OrbisPadColor color=effect_color(++tick);scePadSetLightBar(handle,&color);
  }
  draw_ui();SDL_Delay(50);
 }
 save_config();if(handle>=0)scePadResetLightBar(handle);
 if(renderer)SDL_DestroyRenderer(renderer);if(window)SDL_DestroyWindow(window);SDL_Quit();return 0;
}
