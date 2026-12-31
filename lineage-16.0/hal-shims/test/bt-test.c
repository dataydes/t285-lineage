/* Plays the Android 9 Bluetooth HAL. argv[1] = library to test. */
#include "crt.h"
typedef struct{size_t s;int(*init)(const void*,unsigned char*);int(*op)(int,void*);void(*cleanup)(void);}V;
static int fd;
static int rd(uint8_t*p,int n,int to){while(n){struct pollfd f={fd,POLLIN,0};if(poll(&f,1,to)<=0)return -1;ssize_t r=read(fd,p,n);if(r<=0)return -1;p+=r;n-=r;}return 0;}
/* returns ms until the Command Complete, -1 after 2 s like hci_layer */
static int cmd(int op,int*status){
  uint8_t c[4]={1,op&255,op>>8,0},e[260];int64_t t=ms();write(fd,c,4);
  for(;;){ if(rd(e,1,2000)||e[0]!=4||rd(e+1,2,2000)||rd(e+3,e[2],2000))return -1;
    if(e[1]==0x0e&&(e[4]|e[5]<<8)==op){*status=e[6];return (int)(ms()-t);} }
}
int main(int c,char**v){
  (void)c; void*h=dlopen(v[1],RTLD_NOW); if(!h){printf("%s\n",dlerror());return 2;}
  V*l=dlsym(h,"BLUETOOTH_VENDOR_LIB_INTERFACE"); unsigned char a[6]={0}; int fds[4]={0},st=-1,t;
  CHECK(!l->init((void*)1,a),"init");
  for(int round=0;round<2;round++){
    int n=l->op(3,fds); fd=fds[0]; CHECK(n==1&&fd>=0,"open returns 1 channel");
    t=cmd(0xfca0,&st); CHECK(t>=0,"settings command: %d ms",t);
    t=cmd(0x0c03,&st); CHECK(t>=0,"reset: %d ms",t);
    t=cmd(0x1005,&st); CHECK(t>=0&&!st,"buffer size right after the reset: %d ms",t);
    if(t<0)return 1;
    if(!round){t=cmd(0x1003,&st); CHECK(t>=0&&!st,"lost command repeated: %d ms",t);}
    t=cmd(0xfd53,&st); CHECK(t>=0&&st==1,"refused vendor command: %d ms, status %d",t,st);
    /* 300 data packets of 1021 bytes there and back */
    static uint8_t p[1026],q[1026]; int bad=0; int64_t t0=ms();
    for(int i=0;i<300;i++){p[0]=2;p[1]=1;p[2]=0;p[3]=1021&255;p[4]=1021>>8;for(int k=5;k<1026;k++)p[k]=i*7+k;
      write(fd,p,1026); if(rd(q,1026,2000)){bad=999;break;} for(int k=0;k<1026;k++)bad+=p[k]!=q[k];}
    CHECK(!bad,"300 data packets, %d wrong bytes, %d ms",bad,(int)(ms()-t0));
    int w=0; CHECK(!l->op(7,&w),"wake call accepted");
    usleep(2600000); t=cmd(0x1009,&st); CHECK(t>=0,"command after a pause: %d ms",t);
    int64_t s=ms(); l->op(4,0); CHECK(ms()-s<500,"close: %d ms",(int)(ms()-s));
  }
  l->cleanup(); printf("%d failures\n",failures); return failures;
}
