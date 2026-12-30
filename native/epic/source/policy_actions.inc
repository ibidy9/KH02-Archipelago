uint32_t Kh02ActionOwnership(uint32_t *mask) {
    uint32_t movement,hp,mp;
    if(!mask || !Kh02EpicProgressionOwnership(&movement,&hp,&mp))return 0;
    Kh02DiskBranch *branch=harness_life->branch;
    uint32_t result=0;
    for(uint32_t i=0;i<branch->history_count;i++) {
        uint64_t id=branch->history[i].item;
        result|=id==0x020216?8:id==0x020217?4:id==0x020218?2:id==0x020219?1:0;
    }
    *mask=result;return 1;
}
extern uint32_t Kh02ActionReceiptReady(uint64_t);
