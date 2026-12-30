/* Stands in for camera.sc8830-sprd.so: metadata only, no user pointer for its
 * memory, needs store_meta(true) before recording, like the real one. */
#include "../bionic-mini.h"
#define EXP __attribute__((visibility("default")))
typedef struct M{void*data;size_t size;void*h;void(*release)(struct M*);}M;
typedef struct D D;
typedef void(*TS)(int64_t,int32_t,const M*,unsigned,void*);
EXP int fw=1280,fh=720,released[8],bad_release,released_all;
static TS ts;static M*(*gm)(int,size_t,unsigned,void*);static void*user;static M*meta;static int rec;uint8_t*pic;
static void set_cb(D*d,void*n,void*dc,TS t,void*g,void*u){(void)d;(void)n;(void)dc;ts=t;gm=g;user=u;}
static int store(D*d,int e){(void)d;if(!e)return -38;if(!meta)meta=gm(-1,28,8,0);return 0;}
static int start(D*d){(void)d;if(!meta)return -38;rec=1;return 0;}
static void rel(D*d,const void*o){(void)d;int i=((uint8_t*)o-(uint8_t*)meta->data)/28;if(i<0||i>7||((uint8_t*)o-(uint8_t*)meta->data)%28)bad_release++;else released[i]++;}
EXP void stop_preview(void){if(meta)meta->release(meta);meta=0;rec=0;}
EXP void frame(int i){ if(!pic)pic=malloc(4096*2048);
  for(int y=0;y<fh;y++)for(int x=0;x<fw;x++)pic[y*fw+x]=x*200/fw+y*50/fh;
  for(int y=0;y<fh/2;y++)for(int x=0;x<fw/2;x++){pic[fw*fh+y*fw+2*x]=200;pic[fw*fh+y*fw+2*x+1]=x*100/(fw/2);} /* V=200, U=ramp */
  uint32_t*r=(uint32_t*)((uint8_t*)meta->data+i*28);r[0]=0;r[1]=1;r[2]=(uint32_t)pic;r[3]=fw;r[4]=fh;ts(1234567890123LL+i,0x20,meta,i,user);}
EXP const char*vs="preferred-preview-size-for-video=1x1;video-size-values=2x2;video-size=1280x720;zsl=0";
static char*getp(D*d){(void)d;return(char*)vs;} static void putp(D*d,char*p){(void)d;(void)p;}
static void release(D*d){(void)d;stop_preview();released_all++;}
/* preview: set_window repeats the settings, stop cancels every buffer, like the real one */
typedef struct W{int(*dq)(struct W*,void**,int*);int(*eq)(struct W*,void*);int(*ca)(struct W*,void*);int(*cnt)(struct W*,int);int(*geo)(struct W*,int,int,int);void*crop;int(*us)(struct W*,int);void*x[4];}W;
static W*pw;static void*pb[8];
static int set_win(D*d,void*w){(void)d;pw=w;if(!w)return 0;pw->us(pw,0x130);pw->cnt(pw,8);pw->geo(pw,fw,fh,17);pw->us(pw,0x130);return 0;}
EXP void win_start(void){int s;for(int i=0;i<8;i++)pw->dq(pw,&pb[i],&s);for(int i=0;i<20;i++){void*b;pw->eq(pw,pb[i%8]);pw->dq(pw,&b,&s);}}
EXP int win_stop(void){int bad=0;for(int i=0;i<8;i++){if(*(int*)pb[i]!=0x600D)bad++;pw->ca(pw,pb[i]);}return bad;}
static void*ops[23]={[0]=set_win,[1]=set_cb,[8]=store,[9]=start,[12]=rel,[18]=getp,[19]=putp,[21]=release};
static uint32_t dev[18];
EXP int closed;static int cl(D*d){(void)d;stop_preview();closed++;return 0;}
static int op(void*m,const char*id,void**d){(void)m;(void)id;dev[15]=(uint32_t)cl;dev[16]=(uint32_t)ops;*d=dev;return 0;}
static struct{int(*o)(void*,const char*,void**);}me={op};
static int num(void){return 2;} static int info(int i,void*p){(void)p;return i>1?-22:0;}
EXP struct{uint32_t a[5];void*m;uint32_t b[26];int(*n)(void);int(*i)(int,void*);uint32_t r[10];}HMI={.m=&me,.n=num,.i=info};
