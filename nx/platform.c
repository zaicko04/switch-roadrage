#include <switch.h>
#include "port/platform.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <errno.h>

// R12: boot.log through a memory ring. Every line used to be a synchronous SD write (stderr is
// unbuffered), and a burst of lines stalled the game for tens of ms (R10/R11 [hitch] lines next
// to the [R8 ax] traces). A low-priority thread on core 2 writes the ring out every 50 ms; a
// fatal error writes it out at once, and crash.c copies what is still unwritten into crash.log.
enum { LOG_RING = 1 << 18 };
static char logRing[LOG_RING];
static volatile u32 logHead, logTail; // bytes appended / written (free-running)
static Mutex logAppend, logFlush;
static Thread logThread;
static bool logStarted;
static void log_flush(void){
    mutexLock(&logFlush);
    u32 head=__atomic_load_n(&logHead,__ATOMIC_ACQUIRE), tail=logTail;
    while(tail!=head){
        u32 at=tail%LOG_RING, n=head-tail;
        if(n>LOG_RING-at) n=LOG_RING-at;
        fwrite(logRing+at,1,n,stderr);
        tail+=n;
    }
    __atomic_store_n(&logTail,tail,__ATOMIC_RELEASE);
    mutexUnlock(&logFlush);
}
void nx_log_flush(void){ log_flush(); }
// What is in the ring but not yet in boot.log (crash.c, exception context: no locks).
u32 nx_log_unwritten(const char **first,u32 *firstLen,const char **second){
    u32 head=logHead, tail=logTail;
    if(head-tail>LOG_RING) tail=head-LOG_RING;
    u32 at=tail%LOG_RING, n=head-tail, a=n<LOG_RING-at?n:LOG_RING-at;
    *first=logRing+at; *firstLen=a; *second=logRing;
    return n;
}
static void log_writer(void *unused){
    (void)unused;
    for(;;){ svcSleepThread(50000000LL); log_flush(); }
}
static void message(const char *fmt,va_list args){
    char s[768];
    int n=vsnprintf(s,sizeof s,fmt,args);
    if(n<0) return;
    size_t len=(size_t)n<sizeof s-1?(size_t)n:sizeof s-2;
    s[len++]='\n';
    svcOutputDebugString(s,len);
    if(!logStarted){
        // Before the writer exists (start-up): write through, as before R12.
        mutexLock(&logAppend);
        if(!logStarted){
            logStarted=true;
            if(R_FAILED(threadCreate(&logThread,log_writer,NULL,NULL,0x4000,0x3F,2)) ||
               R_FAILED(threadStart(&logThread))) logStarted=false;
        }
        mutexUnlock(&logAppend);
        if(!logStarted){ fwrite(s,1,len,stderr); return; }
    }
    mutexLock(&logAppend);
    if(logHead+len-__atomic_load_n(&logTail,__ATOMIC_ACQUIRE)>LOG_RING){
        mutexUnlock(&logAppend);
        log_flush(); // the writer is behind: make room (rare)
        mutexLock(&logAppend);
    }
    for(size_t i=0;i<len;i++) logRing[(logHead+i)%LOG_RING]=s[i];
    __atomic_store_n(&logHead,logHead+(u32)len,__ATOMIC_RELEASE);
    mutexUnlock(&logAppend);
}
void port_log(const char *fmt,...){
    va_list a; va_start(a,fmt); message(fmt,a); va_end(a);
}
void port_fatal(const char *fmt,...){
    va_list a; va_start(a,fmt); message(fmt,a); va_end(a);
    log_flush();
    abort();
}
static void check(Result rc,const char *op){
    if(R_FAILED(rc)) port_fatal("%s: %08x",op,rc);
}
uint64_t port_time_us(void){return armTicksToNs(armGetSystemTick())/1000;}
int64_t port_unix_time_us(void){
    struct timeval now;
    if(gettimeofday(&now,NULL)) port_fatal("gettimeofday: %d",errno);
    return (int64_t)now.tv_sec*1000000+now.tv_usec;
}
void port_sleep_us(uint32_t us){svcSleepThread((int64_t)us*1000);}
void port_yield(void){svcSleepThread(0);}
void *port_arena_alloc(size_t size){
    void *p=memalign(32,size);
    if(!p) port_fatal("arena allocation %u",(unsigned)size);
    return p;
}
#define BASE "sdmc:/switch/RoadRage-NX"
const char *port_data_dir(void){return BASE "/GSPP69/files";}
const char *port_save_dir(void){
    const char *paths[]={"sdmc:/switch",BASE,BASE "/save"};
    for(int i=0;i<3;i++){
        struct stat st;
        if(mkdir(paths[i],0777) && (errno!=EEXIST || stat(paths[i],&st) || !S_ISDIR(st.st_mode)))
            port_fatal("Cannot create %s: %d",paths[i],errno);
    }
    return BASE "/save";
}
struct PortThread {Thread thread;void *(*fn)(void *);void *arg;};
struct PortMutex {RMutex m;};
struct PortCond {CondVar cv;};
static void entry(void *data){
    PortThread *t=data;
    t->fn(t->arg);
}
PortThread *port_thread_create(void *(*fn)(void *),void *arg,size_t size,const char *name){
    PortThread *t=calloc(1,sizeof *t);
    if(!t || size>0x1000000) port_fatal("invalid thread allocation: %s",name);
    t->fn=fn;t->arg=arg;
    size=size<65536?65536:(size+4095)&~4095u;
    check(threadCreate(&t->thread,entry,t,NULL,size,44,-2),name);
    check(threadStart(&t->thread),name);
    return t;
}
uintptr_t port_thread_id(void){return threadGetCurHandle();}
PortMutex *port_mutex_create(void){
    PortMutex *m=malloc(sizeof *m);
    if(!m)port_fatal("mutex allocation");
    rmutexInit(&m->m);
    return m;
}
void port_mutex_lock(PortMutex *m){rmutexLock(&m->m);}
void port_mutex_unlock(PortMutex *m){rmutexUnlock(&m->m);}
PortCond *port_cond_create(void){
    PortCond *c=malloc(sizeof *c);
    if(!c) port_fatal("condition allocation");
    condvarInit(&c->cv);
    return c;
}
void port_cond_wait(PortCond *c,PortMutex *m){
    if(m->m.counter!=1 || !mutexIsLockedByCurrentThread(&m->m.lock))port_fatal("invalid condition lock");
    m->m.counter=0;
    Result rc=condvarWait(&c->cv,&m->m.lock);
    m->m.counter=1;
    check(rc,"condition wait");
}
void port_cond_broadcast(PortCond *c){check(condvarWakeAll(&c->cv),"broadcast");}

static Mutex splitLock;
static Thread worker;
// R8: counting semaphores, not autoclear LEvents. libnx32's leventWait returns true without
// clearing an autoclear event that is already signalled when the wait starts (levent.c, the
// val==2 fast path). The helper often finishes its half before the main thread waits, so the
// stale signal let the next wait return at once: the two threads drifted one job apart and the
// helper re-ran an old job whose IntraJob was gone from the caller's stack (R8 crash.log:
// IntraPixPart on core 1 while core 0 decoded a B picture, far=0x3c). Each semaphoreSignal is
// consumed by exactly one semaphoreWait.
static Semaphore start,finish;
static void (*job)(void *,int);
static void *payload;
static bool ready;
static void split_worker(void *unused){
    for(;;){
        semaphoreWait(&start);
        job(payload,1);
        semaphoreSignal(&finish);
    }
}
void port_split2(void (*fn)(void *,int),void *arg){
    if(!mutexTryLock(&splitLock)){fn(arg,0);fn(arg,1);return;}
    if(!ready){
        semaphoreInit(&start,0);semaphoreInit(&finish,0);
        check(threadCreate(&worker,split_worker,NULL,NULL,131072,44,1),"split worker");
        check(threadStart(&worker),"split start");
        ready=true;
    }
    job=fn;payload=arg;
    semaphoreSignal(&start);
    fn(arg,0);
    semaphoreWait(&finish);
    mutexUnlock(&splitLock);
}
void nx_boot_log_failed(void){
    static const char error[]="RoadRage-NX could not open boot.log";
    svcOutputDebugString(error,sizeof(error)-1);
}
