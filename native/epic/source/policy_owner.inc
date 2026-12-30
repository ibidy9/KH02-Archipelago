/* The production policy command and history router remain the receipt owners.
 * This adapter admits only the five movement/stat items being ported here. */
#include "kh02_stat_popup_transport_v111.inc"
static Kh02PolicyCommandOwner epic_policy;
extern uint32_t Kh02EpicProgressionReconcile(void);

uint32_t Kh02EpicProgressionOwnership(uint32_t *movement,uint32_t *hp,uint32_t *mp) {
    if (!movement || !hp || !mp || GetCurrentThreadId()!=harness_thread ||
        !harness_router || !harness_life || !storage_permit(NULL) ||
        harness_router->closed || harness_router->domain.closed || harness_life->closed ||
        !harness_life->branch || harness_life->branch->closed ||
        !Kh02LifecycleCurrent(harness_life) || !fresh_map || !fresh_map->policy_ready ||
        !accepted_authority ||
        (uint64_t)InterlockedCompareExchange64(&fresh_map->authority,0,0)!=accepted_authority)
        return 0;
    Kh02DiskBranch *branch=harness_life->branch;
    if (branch->history_count>4096)return 0;
    *movement=*hp=*mp=0;
    for(uint32_t i=0;i<branch->history_count;i++) {
        uint64_t id=branch->history[i].item;
        *movement|=id==0x020205?1:id==0x020206?2:id==0x020207?16:0;
        *hp+=id==0x02020b;*mp+=id==0x02020c;
    }
    return 1;
}
#include "policy_actions.inc"
#include "policy_magic.inc"
#include "world_policy.inc"
static uint32_t epic_identity(const Kh02ReceiptIdentity *item,uint64_t revision,void *unused) {
    (void)revision;(void)unused;
    if (item && epic_world_bit(item->item)) return epic_world_receipt(item->item);
    if (!item || !controlled_transport_permit(NULL) ||
        !((item->item>=0x020205 && item->item<=0x020207)||
           item->item==0x02020b || item->item==0x02020c || (item->item>=0x020216 && item->item<=0x020219) || item->item==0x020204 || item->item==0x020208 || (item->item>=0x02021d && item->item<=0x02021f)))return 2;
    if(item->item==0x020208)return Kh02StyleReceiptReady(item->item)?1:2;
    if(item->item==0x020204 || (item->item>=0x02021d && item->item<=0x02021f))return Kh02MagicReceiptReady(item->item)?1:2;
    if(item->item>=0x020216 && item->item<=0x020219)
        return Kh02ActionReceiptReady(item->item)?1:2;
    uint32_t status = Kh02EpicProgressionReconcile();
    if (status == KH02_MEMBER_OK)
        Kh02StatPopupStageV111(&popup_queue_v111, item->item, Kh02LifecycleEpoch(harness_life),
                               popup_cookie_v111());
    return status;
}
static uint32_t epic_commit(void *context,const unsigned char *proposal,uint32_t size) {
    return Kh02HistoryRouterExecute(context,proposal,size,epic_identity,NULL);
}
static uint32_t epic_apply(void *unused,const Kh02PolicyProjection *p) {
    (void)unused;uint32_t movement,hp,mp;
    if (!p || !controlled_transport_permit(NULL) ||
        !Kh02EpicProgressionOwnership(&movement,&hp,&mp) ||
        p->hp_items!=hp || p->mp_items!=mp || p->ability_mask || p->spell_mask || !epic_world_matches(p->world_mask))
        return 2;
    return Kh02EpicProgressionReconcile();
}
static uint32_t epic_policy_setup(uint32_t status) {
    unsigned char binding[32];uint64_t challenge;
    if(status!=1)return status;
    if(!fresh_map || !harness_router || !harness_life || !harness_life->branch)return 2;
    Kh02ReceiptScope *s=&harness_life->branch->scope;
    if(Kh02PolicyScopeBinding(s->team,s->slot,s->seed,s->seed_size,binding)!=1 ||
       Kh02PolicyProcessChallenge(&challenge)!=1 ||
       Kh02PolicyCommandBind(&epic_policy,s->cookie,challenge,binding,epic_apply,epic_commit,harness_router)!=1)
        return 2;
    if(difficulty_bind(s->cookie,challenge,binding)!=1)return 2;
    fresh_map->policy_challenge=challenge;
    memcpy(fresh_map->policy_scope,binding,32);
    MemoryBarrier();fresh_map->policy_ready=1;return 1;
}
static uint32_t epic_policy_command(void *raw) {
    Kh02FreshTransportBlock *b=raw;uint32_t status=2;
    if(GetCurrentThreadId()!=harness_thread || !b->policy_ready || b->policy_reserved ||
       !b->requested_authority || b->requested_authority!=accepted_authority)return 2;
    active_authority=b->requested_authority;
    if(!controlled_transport_permit(NULL)){active_authority=0;return 2;}
    Kh02PolicyCommand *copy=VirtualAlloc(NULL,sizeof(*copy),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(copy) {
        memcpy(copy,&b->policy_command,sizeof(*copy));
        if(copy->live_authority==active_authority && controlled_transport_permit(NULL) &&
           copy->generation==Kh02LifecycleEpoch(harness_life))
        {
            Kh02StatPopupBeginV111(&popup_queue_v111);
            status = Kh02PolicyCommandService(&epic_policy, copy);
            Kh02StatPopupFinishV111(&popup_queue_v111, status == KH02_POLICY_OK,
                                    Kh02LifecycleEpoch(harness_life), popup_cookie_v111());
        }
        VirtualFree(copy,0,MEM_RELEASE);
    }
    active_authority=0;return status;
}
