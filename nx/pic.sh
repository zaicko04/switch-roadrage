#!/bin/bash
set -eu
cd /rr/nx
src=/refs/newlib-4.6.0.20260123
mkdir -p out/pic
cd out/pic
export PATH="$DEVKITARM/bin:$PATH"
flags=(-march=armv8-a+crc+crypto -mtune=cortex-a57 -mfloat-abi=softfp -mfpu=neon-fp-armv8 -mtp=soft -fPIC -ftls-model=local-exec -O2 -fno-strict-aliasing -ffunction-sections -fdata-sections -fno-builtin)
for name in c sysbase; do
    cp "$(arm-none-eabi-gcc -print-file-name=lib$name.a)" .
done
for f in assert dtoa envlock findfp fini freer getenv_r init locale localeconv mallocr mlock mprec reallocr setenv_r strtoul svfprintf vfiprintf vfprintf wcrtomb wcsnrtombs exit __atexit __call_atexit categories freopen fopen fseeko gdtoa-gethex gdtoa-hexnan gettzinfo lcltime_r mbrtowc mktime refill siscanf sscanf strtod strtol strtoll strtoull svfiscanf svfscanf tzcalc_limits tzlock tzset_r vsscanf; do
    arm-none-eabi-gcc "${flags[@]}" -D_COMPILING_NEWLIB -D_LIBC -I"$src/newlib/libc/stdlib" -c "$src"/newlib/libc/*/$f.c -o libc_a-$f.o
done
printf "#define HAVE_ELF 1\n#define HAVE_GNU_LD 1\n" >config.h
for f in _exit chdir fstat getreent handle_manager iosupport lseek read sbrk syscall_support write gettod mkdir open pthread rename rmdir stat unlink; do
    arm-none-eabi-gcc "${flags[@]}" -I. -D_BUILDING_LIBSYSBASE -c "$src/libgloss/libsysbase/$f.c" -o libsysbase_libsysbase_a-$f.o
done
arm-none-eabi-ar rcs libc.a libc_a-*.o
arm-none-eabi-ar rcs libsysbase.a libsysbase_libsysbase_a-*.o
cp "$(arm-none-eabi-gcc -print-file-name=libm.a)" .
for f in ef_sqrt e_sqrt ef_atan2 ef_rem_pio2 kf_rem_pio2 sf_atan wf_acos wf_asin wf_log10; do
    arm-none-eabi-gcc "${flags[@]}" -D_COMPILING_NEWLIB -D_LIBC -I"$src/newlib/libm/common" -c "$src/newlib/libm/math/$f.c" -o libm_a-$f.o
done
arm-none-eabi-ar rcs libm.a libm_a-*.o
