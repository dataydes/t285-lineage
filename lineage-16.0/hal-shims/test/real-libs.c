/* Loads the shims from the finished image and makes them load Samsung's real libraries. */
#include "crt.h"
int main(int c,char**v){(void)c;(void)v;
  void*b=dlopen("/system/vendor/lib/libbt-vendor.so",RTLD_NOW);CHECK(b,"Bluetooth shim loads: %s",b?"":dlerror());
  struct{size_t s;int(*i)(void*,unsigned char*);int(*o)(int,void*);void(*c)(void);}*l=b?dlsym(b,"BLUETOOTH_VENDOR_LIB_INTERFACE"):0;
  static void*cb[12]={(void*)48};unsigned char a[6]={2,0,0,0,0,1};int f[4]={0};
  if(l){int r=l->i(cb,a);CHECK(!r,"real libbt-vendor-sprd.so init: %d",r);r=0;CHECK(!l->o(5,f)&&f[0]==2000,"real idle timeout: %d",f[0]);
    r=l->o(3,f);CHECK(r<1,"no serial port here, reported as %d",r);}
  void*h=dlopen("/system/vendor/lib/hw/camera.sc8830.so",RTLD_NOW);CHECK(h,"camera shim loads: %s",h?"":dlerror());
  struct{uint32_t a[32];int(*n)(void);}*m=h?dlsym(h,"HMI"):0;
  /* needs LD_PRELOAD=/system/lib/libatomicshim.so, as in cameraserver.rc; without the sensors the
   * real HAL counts fewer than two cameras, so compare with what it says itself */
  void*o=dlopen("/system/vendor/lib/hw/camera.sc8830-sprd.so",RTLD_NOW);CHECK(o,"real camera HAL loads: %s",o?"":dlerror());
  if(m&&o){int n=m->n(),k=((typeof(m))dlsym(o,"HMI"))->n();CHECK(n==k,"cameras through the shim %d, direct %d",n,k);}
  printf("%d failures\n",failures);return failures;}
