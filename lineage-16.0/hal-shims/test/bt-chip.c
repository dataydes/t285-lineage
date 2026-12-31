/* Stands in for libbt-vendor-sprd.so, with a pretend SC2331 behind it:
 * deaf for 500 ms after a reset, refuses 0xFD53 with a Command Status,
 * loses the first 0x1003, sends a stray byte before 0x1009 and splits its answers. */
#include "../bionic-mini.h"
static int sv[2]; static pthread_t th;
__attribute__((visibility("default"))) int chip_seen, closed, wake_ops;
static int64_t ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (int64_t)t.tv_sec*1000+t.tv_nsec/1000000;}
static int rd(uint8_t*p,int n){while(n){ssize_t r=read(sv[1],p,n);if(r<=0)return -1;p+=r;n-=r;}return 0;}
static void *chip(void *u){
  uint8_t b[8300]; int64_t deaf=0; int lost=0; (void)u;
  while(!rd(b,1)){
    if(b[0]==2){ if(rd(b+1,4)||rd(b+5,b[3]|b[4]<<8))break; int n=5+(b[3]|b[4]<<8);
      for(int o=0;o<n;){ssize_t w=write(sv[1],b+o,n-o);if(w<=0)return 0;o+=w;} continue; }
    if(b[0]!=1||rd(b+1,3)||rd(b+4,b[3]))break;
    if(ms()<deaf)continue;
    chip_seen++;
    int op=b[1]|b[2]<<8;
    if(op==0x1003&&!lost++)continue;
    if(op==0xFD53){uint8_t e[]={4,0x0f,4,1,1,0x53,0xfd};write(sv[1],e,7);continue;}
    uint8_t e[]={0x55,4,0x0e,4,1,b[1],b[2],0};
    int k=op!=0x1009;write(sv[1],e+k,4-k);usleep(3000);write(sv[1],e+4,4);
    if(op==0x0c03)deaf=ms()+500;
  }
  return 0;
}
static int init(const void*c,unsigned char*a){(void)c;(void)a;return 0;}
static int op(int o,void*p){
  if(o==3){socketpair(1,1,0,sv);pthread_create(&th,0,chip,0);((int*)p)[0]=sv[0];return 1;}
  if(o==4){close(sv[0]);pthread_join(th,0);close(sv[1]);closed++;}
  if(o==7)wake_ops++;
  return 0;}
static void cl(void){}
__attribute__((visibility("default"))) const struct{size_t s;int(*i)(const void*,unsigned char*);int(*o)(int,void*);void(*c)(void);}
 BLUETOOTH_VENDOR_LIB_INTERFACE={16,init,op,cl};
