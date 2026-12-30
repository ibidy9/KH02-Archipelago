/* Authenticated policy history is the sole source of spell/style ownership. */
uint32_t Kh02MagicOwnership(uint32_t *mask) {
    uint32_t move,hp,mp;
    if(!mask || !Kh02EpicProgressionOwnership(&move,&hp,&mp))return 0;
    uint32_t value=0,fire=0,ice=0,thunder=0;
    Kh02DiskBranch *branch=harness_life->branch;
    for(uint32_t i=0;i<branch->history_count;i++) {
        uint64_t id=branch->history[i].item;
        if(id==0x02021d)value|=++fire>=2?3:1;
        else if(id==0x02021e)value|=++ice>=2?12:4;
        else if(id==0x02021f)value|=++thunder>=2?48:16;
        else if(id==0x020204)value|=64;
    }
    *mask=value;return 1;
}
uint32_t Kh02StyleOwnership(uint32_t *owned) {
    uint32_t move,hp,mp;
    if(!owned || !Kh02EpicProgressionOwnership(&move,&hp,&mp))return 0;
    *owned=0;
    for(uint32_t i=0;i<harness_life->branch->history_count;i++)
        if(harness_life->branch->history[i].item==0x020208)*owned=1;
    return 1;
}
extern uint32_t Kh02MagicReceiptReady(uint64_t);
extern uint32_t Kh02StyleReceiptReady(uint64_t);
