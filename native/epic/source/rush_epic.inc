/* Observe the existing EGS remote-event callback. Arena entry never awards a round. */
static void epic_rush_event(uint64_t event) {
    static const wchar_t *names[]={L"dw_11_camera_REvt_Battle01_EndCamera_Finish",
        L"dw_12_camera_REvt_Battle02_EndCamera_Finish",L"dw_12_camera_REvt_Battle03_EndCamera_Finish",
        L"dw_11_camera_REvt_Battle04_EndCamera_Finish"};
    if(!event || GetCurrentThreadId()!=owner_thread || !armed || fault)return;
    unsigned round=0;
    for(unsigned i=0;i<4;i++)if(event==menu_name(names[i],0)){round=i+1;break;}
    if(!round)return;
    ++epic_rush.hits;
    epic_rush.reason=1;
    RouteScope r={session.context,Kh02LifecycleEpoch(life),WORLD_WITHIN150,
                  session.gate.current.cookie,Kh02LifecycleCurrent(life)};
    uint64_t table;
    uint32_t stage,again;
    char map[32];
    if(!route_permit(&r) || !route_scope_current(&r) ||
       !read_local(NULL,r.owner,&table,8) || table!=game.base+0x36bf228 ||
       !read_local(NULL,r.owner+0x3340,&stage,4) ||
       !read_local(NULL,r.owner+0x384c,map,32))return;
    unsigned area=!strncmp(map,"/Game/Levels/dw/dw_11/dw_11",32)?11:
                  !strncmp(map,"/Game/Levels/dw/dw_12/dw_12",32)?12:0;
    epic_rush.reason=3;
    if(read_local(NULL,r.owner+0x3340,&again,4) && again==stage &&
       route_permit(&r) && route_scope_current(&r) &&
       rush_complete162(&epic_rush,r.cookie,round,area,stage)) {
        epic_rush.reason = 4;
        local_rush200(r.cookie, r.epoch, round);
    }
}

