# builds the HIDL libril; run from lr/
R=/root/w/rb; SYS=/root/w/rel/sys; GCC=/root/w/kb/tc17/lib/gcc/arm-linux-androideabi/4.9.x/armv7-a/thumb
B=$R/bionic/libc
INC="-nostdinc -nostdinc++ -isystem $R/libcxx/include -isystem $(clang -print-resource-dir)/include -isystem $B/include -isystem $B/kernel/uapi -isystem $B/kernel/uapi/asm-arm -isystem $B/kernel/android/uapi -isystem $B/kernel/android/scsi
 -Isrc -Isrc/include -I$R/../m/hs/ril/include -I$R/ril/include -I$R/ril/librilutils -I$R/gen -I$R/libhidl/base/include -I$R/libhidl/transport/include -I$R/libhidl/transport/token/1.0/utils/include -I$R/hwb/include
 -I$R/core/include -I$R/core/libutils/include -I$R/core/libcutils/include -I$R/core/liblog/include -I$R/core/libsystem/include -I$R/core/base/include -I$R/core/libhardware_legacy/include -I$R/hal/include -I$R/core/libprocessgroup/include"
F="--target=armv7a-linux-androideabi28 -march=armv7-a -mfloat-abi=softfp -mfpu=neon -mthumb -Os -fPIC -fstack-protector-strong -fvisibility=default -ffunction-sections -fdata-sections -DANDROID -DNDEBUG -DNEEDS_VIDEO_CALL_FIELD -D__ANDROID_API__=28 -DOEM_HOOK_DISABLED -DHAVE_SYS_UIO_H -D_FORTIFY_SOURCE=0 -DLOG_NDEBUG=0 -w $INC $X"
