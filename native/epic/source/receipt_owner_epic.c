static void main_road_meter275(void);
static void epic_castle_stage(void);
static void Kh02GoalObservationBind(unsigned long long,const unsigned char *,unsigned int);
#include <stdint.h>
static unsigned int travel_install_all(uintptr_t);
static unsigned int epic_menu_install(uintptr_t);
static void diagnostic_epoch(void);
static void action_epoch_reset(void);
static void action_publish(void);
static unsigned int action_install_all(uintptr_t);
static void magic_reconcile(void);
static void magic_publish(void);
static unsigned int magic_install_all(uintptr_t);
/* EGS consumable acceptance adapter. Reuses the shared session and mixed
   delivery implementation; no ability/stat/world-restart patches are installed. */
#include <windows.h>
#include "kh02_controlled_owner_candidate.h"
#include "kh02_owner_reader.h"
#include "kh02_game_grant_candidate.h"
static Kh02SessionCandidate session;
static Kh02Lifecycle *life;
static Kh02GameGrantContext game;
static Kh02MixedDelivery *delivery;
static Kh02GrantCheck permit;
static void *permit_context;
static DWORD owner_thread;
static uint64_t seen_epoch;
static volatile LONG armed, fault, flight;
void *kh02_stat_trampoline;
extern void kh02_stat_thunk(void);

static int read_local(void *unused,uint64_t address,void *out,uint32_t size) {
    SIZE_T got=0;(void)unused;
    return ReadProcessMemory(GetCurrentProcess(),(void *)(uintptr_t)address,out,size,&got) && got==size;
}
static uint32_t on_thread(void) {
    if(GetCurrentThreadId()==owner_thread)return 1;
    InterlockedExchange(&fault,1);return 0;
}
static uint32_t sync_epoch(void) {
    uint64_t epoch=Kh02LifecycleEpoch(life);
    if(epoch==seen_epoch)return 1;
    seen_epoch=epoch;diagnostic_epoch();action_epoch_reset();game.cache=0;session.context=session.world=0;
    Kh02GateInvalidate(&session.gate);return 0;
}
static uint32_t active(void *unused) {
    (void)unused;
    return on_thread() && InterlockedCompareExchange(&armed,0,0) &&
        !InterlockedCompareExchange(&fault,0,0) && sync_epoch() &&
        permit && permit(permit_context)==1;
}
uint32_t Kh02EpicProgressionReconcile(void);
__declspec(dllexport) volatile LONG Kh02SkippedStatSamples;
__declspec(dllexport) volatile LONG Kh02OwnerStatSamples;
void kh02_stat_capture(void *cache) {
    Kh02SessionSample sample;
    /* This is a passive observation. A worker must never touch the owner's
       session or permanently revoke it. Mutating commands still check on_thread. */
    if (GetCurrentThreadId() != owner_thread) {
        InterlockedIncrement(&Kh02SkippedStatSamples);
        return;
    }
    InterlockedIncrement(&Kh02OwnerStatSamples);
    InterlockedIncrement(&flight);
    if(on_thread() && InterlockedCompareExchange(&armed,0,0) &&
       !InterlockedCompareExchange(&fault,0,0)) {
        sync_epoch();game.cache=(uint64_t)(uintptr_t)cache;
        if(Kh02OwnerReadSample(read_local,NULL,game.base,game.cache,
                              session.gate.current.generation,&sample)!=KH02_GATE_OK ||
           Kh02SessionObserve(&session,&sample)!=KH02_GATE_OK) {
            if(session.context || session.gate.ready)Kh02GateInvalidate(&session.gate);
            session.context=session.world=0;
        }
    }
    Kh02EpicProgressionReconcile();magic_reconcile();
    InterlockedDecrement(&flight);
    epic_castle_stage();
    main_road_meter275();
}
uint32_t Kh02GrantOwnerArm(uintptr_t base,Kh02Lifecycle *l,uint64_t cookie,uint64_t nonce) {
    void *found=NULL;DWORD old,ignored;
    if(life || !l || !cookie || !nonce || base<0x10000 ||
       base>0x7fffffffffffULL-0x04efc000)return KH02_MEMBER_REFUSED;
    void *volatile *cell=(void *volatile *)(base+0x3769b60);
    if(!read_local(NULL,(uint64_t)(uintptr_t)cell,&found,8) || found!=(void *)(base+0x5c1020))
        return KH02_MEMBER_REFUSED;
    if(Kh02SessionInit(&session,cookie)!=KH02_GATE_OK)return KH02_MEMBER_REFUSED;
    life=l;owner_thread=GetCurrentThreadId();seen_epoch=Kh02LifecycleEpoch(life);
    game=(Kh02GameGrantContext){base,0,&session,read_local,NULL,active,NULL};
    kh02_stat_trampoline=(void *)(base+0x5c1020);
    if(!VirtualProtect((void *)cell,8,PAGE_READWRITE,&old))return KH02_MEMBER_REFUSED;
    found=InterlockedCompareExchangePointer(cell,(void *)kh02_stat_thunk,kh02_stat_trampoline);
    BOOL restored=VirtualProtect((void *)cell,8,old,&ignored);
    if(found!=kh02_stat_trampoline || !restored){InterlockedExchange(&fault,1);return KH02_MEMBER_REFUSED;}
    diagnostic_epoch();
    if(action_install_all(base)!=KH02_OK){InterlockedExchange(&fault,1);return KH02_MEMBER_REFUSED;}
    if(magic_install_all(base)!=KH02_OK){InterlockedExchange(&fault,1);return KH02_MEMBER_REFUSED;}
    if(travel_install_all(base)!=KH02_OK || epic_menu_install(base)!=KH02_OK){InterlockedExchange(&fault,1);return KH02_MEMBER_REFUSED;}
    InterlockedExchange(&armed,1);return KH02_MEMBER_OK;
}
uint32_t Kh02GrantOwnerStop(void) {
    InterlockedExchange(&armed,0);
    if(owner_thread && !on_thread())return KH02_BUSY;
    if(owner_thread)Kh02SessionStop(&session);
    return InterlockedCompareExchange(&flight,0,0)?KH02_BUSY:KH02_OK;
}
uint32_t Kh02GrantOwnerFlight(void) {return (uint32_t)InterlockedCompareExchange(&flight,0,0);}
uint32_t Kh02ControlledOwnerBind(Kh02SaveRouter *router,Kh02GrantCheck check,void *context) {
    if(delivery || !check || !on_thread() || !life)return KH02_MEMBER_REFUSED;
    permit=check;permit_context=context;
    delivery=Kh02MixedDeliveryCreate(router,&game);
    return delivery?KH02_MEMBER_OK:KH02_MEMBER_REFUSED;
}
uint32_t Kh02ControlledOwnerExecute(uint64_t epoch,uint64_t sequence,uint32_t kind,
                                    const unsigned char *proposal,uint32_t size,Kh02MixedOutcome *out) {
    /* Only consumables are in this lab's supported item list. */
    if(kind!=KH02_MIXED_CONSUMABLE
#ifdef KH02_EGS_WARDROBE
       && kind!=KH02_MIXED_WARDROBE && kind!=KH02_MIXED_AREA_MAP && kind!=KH02_MIXED_ZODIAC
#endif
    )return KH02_MEMBER_REFUSED;
    return Kh02MixedDeliveryExecute(delivery,epoch,sequence,kind,proposal,size,out);
}
#ifdef KH02_EGS_MENU
#include "menu_access_epic.inc"
#endif
#include "popup_ready_v273.h"
static int epic_opening_notice_ready(uintptr_t);
static void gameplay_preflight(void);
uint32_t Kh02ControlledOwnerProbe(uint64_t *epoch,unsigned char *data,uint32_t capacity,uint32_t *size) {
    uint32_t status=Kh02MixedDeliveryProbe(delivery,epoch,data,capacity,size);
#ifdef KH02_EGS_MENU
    /* Receipt membership must succeed before touching a loaded save's menus. */
    Kh02EgsMenuProbeStatus=status;
    Kh02EgsMenuStage=0;
    if(status==KH02_MEMBER_OK && !menu_access())return KH02_MEMBER_REFUSED;
#endif
    if (status==KH02_BANK_OK && (!popup_ready273(read_local,NULL,game.base,session.context) ||
                                !epic_opening_notice_ready(session.context))) {
        *epoch=0;
        *size=0;
        return KH02_BANK_BUSY;
    }
    if(status==KH02_MEMBER_OK){Kh02GoalObservationBind(*epoch,data,*size);Kh02EpicProgressionReconcile();magic_reconcile();gameplay_preflight();action_publish();magic_publish();}
    return status;
}

/* FName find-only, same exact EGS resolver used by the passed Forest router. */
static uint64_t start_name(const wchar_t *text, int add) {
    typedef uint64_t *(__fastcall *Name)(uint64_t *, const wchar_t *, int);
    uint64_t result = 0;
    if ((add!=0 && add!=1) || !active(NULL)) return 0;
    return ((Name)(game.base + 0xb74aa0))(&result, text, add) == &result ? result : 0;
}
#include "kh02_area_map_lookup_v101.inc"

static uint32_t zodiac_event_guard(void);
#include "kh02_zodiac_refresh_v99.inc"

#include "preflight.inc"

#include "progression_owner.inc"

#include "action_owner.inc"

#include "magic_owner.inc"

#include "chest_owner.inc"

#include "objective_owner.inc"

#include "travel_owner.inc"

#include "epic_menu.inc"
#include "epic_notice.inc"
#include "castle_meter_sample.inc"
#define busy progression_busy
#include "main_road_meter_v275.inc"
#undef busy

__declspec(dllexport) uint32_t Kh02SdkMovementOwnershipV1(
    uint32_t version, uint32_t size, uint32_t *mask) {
    uint32_t hp, mp;
    if (!mask || version != 1 || size != sizeof(*mask)) return 0;
    *mask = 0;
    if (GetCurrentThreadId() != owner_thread || !armed || fault || flight ||
        progression_busy || session.stopped || session.uncertain ||
        session.gate.busy || !session.context) return 0;
    return Kh02EpicProgressionOwnership(mask, &hp, &mp);
}
