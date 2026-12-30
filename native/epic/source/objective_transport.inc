extern void Kh02EpicNoticePump(void);
extern uint32_t Kh02CustomPopupRequestV115(const void *,uint32_t);
extern uint32_t Kh02EpicChestRead(void *,uint32_t,uint32_t,uint32_t *);
extern uint32_t Kh02EpicObjectiveRead(void *,uint32_t,uint32_t,uint32_t *);
static uint32_t epic_chest_command(void *raw) {
    Kh02FreshTransportBlock *b=raw;uint32_t result=2,written=0;
    unsigned char packet[248]={0};
    if(GetCurrentThreadId()!=harness_thread || !b->requested_authority ||
       b->requested_authority!=accepted_authority || b->proposal_size!=40)return 2;
    active_authority=b->requested_authority;
    if(controlled_transport_permit(NULL)) {
        Kh02StatPopupServiceV111();
        Kh02EpicNoticePump();
        memcpy(packet,b->proposal,40);
        uint32_t action;memcpy(&action,packet+32,4);
        if(action==2 || action==11)result=Kh02EpicObjectiveRead(packet,40,sizeof(packet),&written);
        else if(action==4)result=Kh02EpicChestRead(packet,40,sizeof(packet),&written);
        if(result==1 && (written==56 || written==168 || written==248)){memcpy(b->proposal,packet,written);b->proposal_size=written;}
    }
    active_authority=0;return result;
}

static uint32_t epic_notice_command(void *raw) {
    Kh02FreshTransportBlock *b=raw;
    if(GetCurrentThreadId()!=harness_thread || !b->requested_authority ||
       b->requested_authority!=accepted_authority || b->proposal_size!=360)return 2;
    active_authority=b->requested_authority;
    uint32_t result=controlled_transport_permit(NULL)?Kh02CustomPopupRequestV115(b->proposal,360):2;
    active_authority=0;
    return result;
}
