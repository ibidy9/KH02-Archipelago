#include "transport_bridge.h"
#include "kh02_lifecycle_grant_candidate.h"
static void epic_drop_service(void) {
    LocalDropEvent193 event;
    Kh02SessionSample sample;
    Kh02ReceiptGrant packet;
    Kh02ReflectedGrantAdapter adapter;
    Kh02UE4SSRequest request;
    if (!epic_drop_policy.count || !active(NULL)) return;
    uint64_t cookie=session.gate.current.cookie, epoch=Kh02LifecycleEpoch(life);
    local_drop_epoch193(&epic_drop_policy,cookie,epoch);
    if (!epic_drop_policy.count || !local_authorized193(cookie,epoch,epic_drop_policy.pending[0].group) ||
        !popup_ready273(read_local,NULL,game.base,session.context) ||
        InterlockedCompareExchange(&progression_busy,1,0)) return;
    if (Kh02GameGrantPrepare(&game,Kh02LifecycleCurrent(life),1,&packet,&sample)==KH02_MEMBER_OK &&
        sample.context==session.context && Kh02UE4SSTransportAttach(&packet,sample.provider,&adapter,&request) &&
        cookie==session.gate.current.cookie && epoch==Kh02LifecycleEpoch(life) &&
        local_source198(sample.context,epic_drop_policy.pending[0].group) &&
        local_drop_take193(&epic_drop_policy,&event) && packet.before.counts[event.battle]<99) {
        if (!Kh02LifecycleLocalGrant193(life,epoch,event.battle,&packet)) InterlockedExchange(&fault,1);
    }
    InterlockedExchange(&progression_busy,0);
}
