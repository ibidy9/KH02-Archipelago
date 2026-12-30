#include "popup_ready_v273.h"
static int popup_sample_v111(Kh02SessionSample *s, uint64_t epoch) {
    return GetCurrentThreadId() == owner_thread && active(NULL) &&
            epoch && epoch == Kh02LifecycleEpoch(life) &&
           !session.stopped && !session.uncertain && !session.gate.busy &&
           Kh02OwnerReadSample(read_local, NULL, game.base, game.cache,
                               session.gate.current.generation, s) == KH02_GATE_OK &&
           s->phase == 3 && !s->title_flags && !s->pending_map && !(s->travel_flags & 1) &&
           !s->world_flag && s->context == session.context && s->world == session.world &&
           s->provider == session.gate.current.provider;
}

static int popup_same_v111(const Kh02SessionSample *s, uint64_t epoch) {
    Kh02SessionSample again;
    return popup_sample_v111(&again, epoch) && !memcmp(s, &again, sizeof(again));
}

static int popup_pointer_v111(uint64_t p) {
    return p >= 0x10000 && p < 0x7fffffff0000ULL;
}

static int popup_vtable_v111(uint64_t obj, uint64_t *vt) {
    return popup_pointer_v111(obj) && read_local(NULL, obj, vt, 8) &&
           *vt >= game.base + 0x3579000 && *vt < game.base + 0x4456fa6;
}


#define busy progression_busy
#include "kh02_custom_popup_owner_v115.inc"
#include "kh02_stat_popup_owner_v111.inc"
#undef busy
#include "epic_forest_drop.inc"
static void epic_mickey_tick(void);
void Kh02EpicNoticePump(void){epic_mickey_tick();Kh02CustomPopupServiceV115();epic_drop_service();}

#define busy progression_busy
#include "trap_probe_v242.inc"
#undef busy

extern unsigned Kh02EpicDeathEnabled(void);
#define busy progression_busy
#include "death_observation_v250.inc"
#include "deathlink_v249.inc"
#undef busy
static int epic_death_install(uintptr_t base){
    if(!Kh02EpicDeathEnabled())return KH02_OK;
    if(!death_init250())return KH02_MEMBER_REFUSED;
    return install(menu_entries+11,(void*)(base+0x518ff0),death_prefix250,sizeof(death_prefix250),
                   death_observe250,&death_trampoline250);
}

extern unsigned Kh02EpicMickeyMode(void);
extern uint64_t Kh02EpicMickeyCookie(void);
#pragma push_macro("is_active")
#undef is_active
#define is_active active
#define busy progression_busy
#include "mickey_trace_v167.inc"
#undef busy
#pragma pop_macro("is_active")
static int epic_mickey_install(uintptr_t base){
    unsigned mode=Kh02EpicMickeyMode();
    if(!mode)return KH02_OK;
    if(Kh02MickeyConfigure172(Kh02EpicMickeyCookie(),mode)!=1)return KH02_MEMBER_REFUSED;
    return install(menu_entries+12,(void*)(base+0x4c7500),mickey_prefix167,sizeof(mickey_prefix167),
                   mickey_observe167,&mickey_trampoline167);
}
static void epic_mickey_tick(void){
    if (!mickey_mode168 || !active(NULL))return;
    Kh02SessionSample sample;
    uint64_t epoch=Kh02LifecycleEpoch(life);
    if (popup_sample_v111(&sample,epoch) && popup_ready273(read_local,NULL,game.base,sample.context)){
        MickeyControl168 request={0};
        request.magic=0x38364b4d;request.version=1;request.size=sizeof(request);
        request.command=2;request.request=1;request.epoch=epoch;request.cookie=mickey_cookie168;
        uint32_t owned=0;
        char map[32];
        if(Kh02MickeyOwnership171(&owned) && owned &&
           read_local(NULL,sample.context+0x384c,map,sizeof(map)) &&
           !memcmp(map,"/Game/Levels/dw/dw_09/dw_09",26) &&
           !((unsigned char(__fastcall *)(void *))(game.base+0x1eb15d0))((void*)(uintptr_t)sample.world))
            mickey_process168(&request);
    }
    journey229();
    catchup224();
}
