/* Plays Android 9's camera service. argv: shim, stand-in HAL */
#include "crt.h"
typedef struct M{void*data;size_t size;void*h;void(*release)(struct M*);size_t bs;int alive;}M;
static M pool[16];static int np,nouser;
static void put(M*m){m->alive=0;free(m->data);}
static M*get(int fd,size_t s,unsigned n,void*u){(void)fd;if(u!=(void*)77){nouser++;return 0;}M*m=&pool[np++];m->data=malloc(s*n+64);memset(m->data,0xEE,s*n+64);m->size=s*n;m->release=put;m->bs=s;m->alive=1;return m;}
static const M*lm;static unsigned li;static int n;static int64_t lt;
static void ts(int64_t t,int32_t msg,const M*m,unsigned i,void*u){(void)msg;(void)u;lm=m;li=i;lt=t;n++;}
typedef struct{uint32_t c[16];void**ops;void*p;}D;
typedef struct{uint32_t a[5];struct{int(*o)(void*,const char*,D**);}*m;uint32_t b[26];int(*n)(void);int(*i)(int,void*);}H;
/* Android 9's window: every setting frees all buffers */
static int bufs[8],nq,sets,lost;static void drop(void){sets++;for(int i=0;i<8;i++)bufs[i]=0xDEAD;}
static int dq(void*w,void**b,int*s){(void)w;int i=nq++%8;if(bufs[i]!=0x600D)bufs[i]=0x600D;*b=&bufs[i];*s=1;return 0;}
static int eq(void*w,int*b){(void)w;lost+=*b!=0x600D;return 0;} static int cnt(void*w,int n){(void)w;(void)n;drop();return 0;}
static int geo(void*w,int x,int y,int f){(void)w;(void)x;(void)y;(void)f;drop();return 0;}
static void*winops[11]={dq,eq,eq,cnt,geo,0,cnt};
#define F(i,T) ((T)d->ops[i])
int main(int c,char**v){(void)c;
  void*h=dlopen(v[1],RTLD_NOW),*o=dlopen(v[2],RTLD_NOW);if(!h||!o){printf("%s\n",dlerror());return 2;}
  H*m=dlsym(h,"HMI");D*d;int*fw=dlsym(o,"fw"),*fh=dlsym(o,"fh"),*rl=dlsym(o,"released"),*br=dlsym(o,"bad_release");const char**vs=dlsym(o,"vs");void(*frame)(int)=dlsym(o,"frame");void(*stopp)(void)=dlsym(o,"stop_preview");
  CHECK(m->n()==2&&m->i(0,0)==0&&m->i(5,0)==-22,"module: two cameras");
  static const struct{int fw,fh,w,h;const char*s;}T[]={{1280,720,1280,720,"video-size-values=9x9;video-size=1280x720;a=b"},{1024,768,1280,720,"video-size=1280x720"},{1280,720,640,480,"a=1;video-size=640x480"},{640,480,176,144,"video-size=176x144;x=y"}};
  for(int k=0;k<4;k++){int w=T[k].w,hh=T[k].h;
    CHECK(!m->m->o(m,"0",&d),"open"); if(k==1)m->m->o(m,"0",&d); /* open twice, as the HAL allows */
    F(1,void(*)(D*,void*,void*,void*,void*,void*))(d,0,0,ts,get,(void*)77);
    CHECK(F(8,int(*)(D*,int))(d,1)==-38&&F(8,int(*)(D*,int))(d,0)==0,"metadata refused, pictures accepted");
    *fw=T[k].fw;*fh=T[k].fh;*vs=T[k].s;
    CHECK(F(9,int(*)(D*))(d)==0,"recording %dx%d from %dx%d",w,hh,*fw,*fh);
    int bad=0,rbad=0;int64_t t0=ms();
    for(int i=0;i<16;i++){int s=i%8,b=rl[s];n=0;frame(s);uint8_t*p=(uint8_t*)lm->data+s*lm->bs;
      if(n!=1||li!=(unsigned)s||lm->bs!=(size_t)w*hh*3/2||lt!=1234567890123LL+s){bad=-1;break;}
      if(i==5){uint8_t*uv=p+w*hh;int prev=-1;
        for(int x=0;x<w;x++){if(p[x]+2<prev)bad++;prev=p[x];}
        for(int j=0;j<w*hh/2;j+=2){if(uv[j]>100||uv[j+1]!=200)bad++;}
        uint8_t*end=(uint8_t*)lm->data+lm->bs*8;for(int j=0;j<64;j++)bad+=end[j]!=0xEE;
        if(p[0]+p[w*hh-1]<200)bad++;}
      F(12,void(*)(D*,const void*))(d,p);rbad+=rl[s]!=b+1;}
    CHECK(!bad,"pictures right (%d wrong), %d ms for 16",bad,(int)(ms()-t0));
    CHECK(!rbad&&!*br,"frames given back to the HAL");
    if(k==2){stopp();F(12,void(*)(D*,const void*))(d,(uint8_t*)lm->data);CHECK(1,"late frame after the preview stopped");}
    int*cl=dlsym(o,"closed"),c0=*cl; if(k&1)F(21,void(*)(D*))(d); /* Android 9 closes without release */
    CHECK(((int(*)(D*))d->c[15])(d)==0&&*cl==c0+1,"closed %s release",k&1?"after":"without");int al=0;for(int i=0;i<np;i++)al+=pool[i].alive;CHECK(!al,"all memory released");
  }
  {CHECK(!m->m->o(m,"1",&d),"open for the preview window");void(*st)(void)=dlsym(o,"win_start");int(*sp)(void)=dlsym(o,"win_stop");
   int(*sw)(D*,void*)=F(0,int(*)(D*,void*));*fw=720;*fh=480;sw(d,winops);CHECK(sets==4,"settings reach the window (%d)",sets);
   st();sw(d,winops);CHECK(sets==4,"same settings with the preview running are dropped");st();CHECK(!sp()&&!lost,"buffers still good when the preview stops");
   sets=0;sw(d,winops);CHECK(sets==4,"after the preview stops they reach the window again (%d)",sets);
   st();*fw=640;sets=0;sw(d,winops);CHECK(sets>0,"another size is not dropped");sw(d,0);((int(*)(D*))d->c[15])(d);}
  CHECK(!nouser,"memory always asked for with the user pointer");
  printf("%d failures\n",failures);return failures;}
