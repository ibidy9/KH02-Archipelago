/* Reconcile authenticated ownership on the existing game-thread callback.
 * Native item grants still require the stricter per-command permission. */
#include "movement_projection_v209.inc"
#include "kh02_stat_projection_v105.h"
extern uint32_t Kh02EpicProgressionOwnership(uint32_t *,uint32_t *,uint32_t *);
static uint32_t progression_hp,progression_mp;
static volatile LONG progression_busy;
static int progression_sample(Kh02SessionSample *s) {
    return GetCurrentThreadId()==owner_thread && armed && !fault && sync_epoch() &&
        Kh02OwnerReadSample(read_local,NULL,game.base,game.cache,session.gate.current.generation,s)==1 &&
        s->phase==3 && !s->title_flags && !s->pending_map && !(s->travel_flags&1) && !s->world_flag &&
        s->context==session.context && s->world==session.world &&
        s->attributes==session.gate.current.attributes;
}
static int progression_write(void *unused,uint64_t address,const void *data,uint32_t size) {
    (void)unused;SIZE_T written=0;Kh02SessionSample s;
    uint32_t movement,hp,mp;
    if(!Kh02EpicProgressionOwnership(&movement,&hp,&mp) || !progression_sample(&s) ||
       !((address==s.context+0x28ac && size==1)||(address==s.attributes+0x50 && size==8)))return 0;
    return WriteProcessMemory(GetCurrentProcess(),(void *)(uintptr_t)address,data,size,&written) && written==size;
}
static int progression_stat_read(void *unused,Kh02StatView *out) {
    (void)unused;Kh02SessionSample s,again;uint64_t sub;uint32_t current[3],m,h,p;
    memset(out,0,sizeof(*out));
    if(!Kh02EpicProgressionOwnership(&m,&h,&p)||!progression_sample(&s))return 0;
    out->owner=s.context;out->attributes=s.attributes;out->epoch=Kh02LifecycleEpoch(life);
    if(!read_local(NULL,s.context+0x538,&out->difficulty,4)||
       !read_local(NULL,s.attributes+0x70,out->base,8)||
       !read_local(NULL,s.attributes+0x50,out->maximum,8)||
       !read_local(NULL,s.attributes+0xf8,&sub,8)||sub!=s.context+0x2930||
       !read_local(NULL,sub+0x64,out->bonuses,32)||
       !read_local(NULL,s.provider+0x5dc,current,12))return 0;
    out->current[0]=current[0];out->current[1]=current[2];
    return progression_sample(&again)&&!memcmp(&s,&again,sizeof(s));
}
static int progression_stat_write(void *unused,const Kh02StatView *before,const uint32_t *target) {
    Kh02StatView current;
    return progression_stat_read(unused,&current)&&!memcmp(before,&current,sizeof(current))&&
           progression_write(NULL,before->attributes+0x50,target,8);
}
#include <stdio.h>
#define active_flag armed
#define stat_read progression_stat_read
#include "resource_trace_v210.inc"
#include "resource_carry_v211.inc"
#undef stat_read
#undef active_flag
uint32_t Kh02EpicProgressionReconcile(void) {
    Kh02SessionSample s;uint32_t movement,hp,mp,status;Kh02MeterProjection move;
    Kh02StatProjection stat = {0};
    if(!Kh02EpicProgressionOwnership(&movement,&hp,&mp)||!progression_sample(&s)||
       InterlockedCompareExchange(&progression_busy,1,0))return 2;
    status=Kh02MovementProject209(read_local,progression_write,NULL,s.world,s.context,movement,&move);
    if(status==1)status=Kh02StatProject(progression_stat_read,progression_stat_write,NULL,
                                       hp,mp,progression_hp,progression_mp,&stat);
    resource_projection210(&stat,status,hp,mp);
    status=resource_finish211(&stat,status,hp,mp);
    if(status==1){progression_hp=hp;progression_mp=mp;}
    if(status==3){InterlockedExchange(&fault,1);InterlockedExchange(&armed,0);}
    InterlockedExchange(&progression_busy,0);return status;
}
