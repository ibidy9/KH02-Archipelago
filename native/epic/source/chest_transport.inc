extern uint32_t Kh02EpicChestRead(void *,uint32_t,uint32_t,uint32_t *);
static uint32_t epic_chest_command(void *raw) {
    Kh02FreshTransportBlock *b=raw;uint32_t result=2,written=0;
    unsigned char packet[56]={0};
    if(GetCurrentThreadId()!=harness_thread || !b->requested_authority ||
       b->requested_authority!=accepted_authority || b->proposal_size!=40)return 2;
    active_authority=b->requested_authority;
    if(controlled_transport_permit(NULL)) {
        memcpy(packet,b->proposal,40);
        result=Kh02EpicChestRead(packet,40,sizeof(packet),&written);
        if(result==1 && written==56){memcpy(b->proposal,packet,written);b->proposal_size=written;}
    }
    active_authority=0;return result;
}
