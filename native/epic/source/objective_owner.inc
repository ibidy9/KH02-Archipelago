#include "castle_progress_epic.inc"
/* Reuse the established fixed-reward suppression and bounded state reader. */
#include "kh02_objective_read_v116.h"
static uint32_t objective_owned_v116;
static DWORD objective_protection_v116;
static const unsigned char objective_original_v116[8]={0x5b,0x05,0,0x44,0x8b,0xf8,0x48,0x85};
static const unsigned char objective_patch_v116[8]={0x5b,0x05,0,0x45,0x8b,0xfc,0x48,0x85};
static uint32_t objective_exchange_core_v125(uint32_t enable, uint32_t transition) {
    unsigned char *p = (unsigned char *)(uintptr_t)(game.base + 0x42e4c0);
    const unsigned char *from = enable ? objective_original_v116 : objective_patch_v116;
    const unsigned char *to = enable ? objective_patch_v116 : objective_original_v116;
    LONG64 expected, desired, found;
    DWORD old, ignored;
    int flushed, protected, original;
    if (GetCurrentThreadId() != owner_thread || (flight > 1 && (enable || !transition)))
        return 0;
    if (!enable && !objective_owned_v116)
        return 1;
    if (enable && objective_owned_v116)
        return !memcmp(p, objective_patch_v116, 8);
    original = !enable && !memcmp(p, objective_original_v116, 8);
    if (memcmp(p, from, 8) && !original)
        return 0;
    if (!VirtualProtect(p, 8, PAGE_EXECUTE_READWRITE, &old))
        return 0;
    if (enable) {
        objective_protection_v116 = old;
        objective_owned_v116 = 1;
    }
    memcpy(&expected, from, 8);
    memcpy(&desired, to, 8);
    found =
        original ? expected : InterlockedCompareExchange64((volatile LONG64 *)p, desired, expected);
    flushed = FlushInstructionCache(GetCurrentProcess(), p, 8) != 0;
  protected
    = VirtualProtect(p, 8, objective_protection_v116, &ignored) != 0;
    if (!flushed || !protected || found != expected || memcmp(p, to, 8))
        return 0;
    if (!enable)
        objective_owned_v116 = 0;
    return 1;
}


uint32_t Kh02EpicChecksStop(void) {
    uint32_t objectives=objective_exchange_core_v125(0,0);
    uint32_t chests=Kh02EpicChestStop();
    return objectives && chests;
}
uint32_t Kh02EpicObjectiveRead(void *raw,uint32_t size,uint32_t capacity,uint32_t *written) {
    struct Request { uint64_t magic,epoch,cookie,load; uint32_t action,reserved; } request;
    struct Reply { uint64_t cookie,epoch,load,owner; uint32_t suppressed,reserved,states[51],padding; } reply={0};
    Kh02SessionSample sample,again; Kh02ObjectiveStatesV116 observed; uint64_t epoch;
    _Static_assert(sizeof(request)==40 && sizeof(reply)==248,"objective ABI");
    if(written)*written=0;
    if(!raw || !written || size!=sizeof(request) || capacity<sizeof(reply) || flight || !active(NULL))return 2;
    memcpy(&request,raw,sizeof(request));epoch=Kh02LifecycleEpoch(life);
    if(request.magic!=0x3631314f5041ULL || (request.action!=2 && request.action!=11) || request.reserved ||
       request.epoch!=epoch || request.load!=epoch || request.cookie!=session.gate.current.cookie ||
       !Kh02LifecycleCurrent(life) || Kh02ReceiptOwnerCheck(Kh02LifecycleCurrent(life))!=KH02_MEMBER_OK ||
       !progression_sample(&sample))return 2;
    if(request.action==11)return castle_progress_reply(raw,capacity,written,&sample,epoch,request.cookie);
    if(Kh02ObjectiveReadV116(read_local,NULL,game.base,sample.world,sample.context,&observed)!=KH02_GATE_OK)return 2;
    if(!objective_exchange_core_v125(1,0)){InterlockedExchange(&fault,1);return 5;}
    if(!progression_sample(&again) || memcmp(&sample,&again,sizeof(sample)) ||
       epoch!=Kh02LifecycleEpoch(life) || !active(NULL))return 2;
    reply.cookie=request.cookie;reply.epoch=epoch;reply.load=request.load;
    reply.owner=sample.context;reply.suppressed=1;
    memcpy(reply.states,observed.states,sizeof(reply.states));
    memcpy(raw,&reply,sizeof(reply));*written=sizeof(reply);return 1;
}
