/* Acceptance build for a Zodiac Phantom goal: Tide is closed even after the rush.
   Keep this out of builds for seeds that can select Demon Tide. */
static uint32_t epic_locked_depths_exit(uint64_t *frame) {
    if(!frame || GetCurrentThreadId()!=owner_thread)return 0;
    uint64_t tide=menu_name(L"/Game/Levels/dw/dw_10/dw_10",1);
    uint64_t start=menu_name(L"dw_10_Lv_Start_01",1);
    if(!tide || !start || tide!=frame[1] || start!=frame[2])return 0;
    RouteScope scope={frame[0],Kh02LifecycleEpoch(life),WORLD_DEPTHS150,
                      session.gate.current.cookie,Kh02LifecycleCurrent(life)};
    uint32_t story;
    char map[32];
    if(!route_permit(&scope) ||
       !read_local(NULL,scope.owner+0x3338,&story,sizeof(story)) || story!=410 ||
       !read_local(NULL,scope.owner+0x384c,map,sizeof(map)) ||
       strncmp(map,"/Game/Levels/dw/dw_09/dw_09",sizeof(map)))return 1;
    uint64_t depths=menu_name(L"/Game/Levels/dw/dw_09/dw_09",1);
    uint64_t save=menu_name(L"dw_09_Lv_Save_01",1);
    if(!depths || depths==tide || !save || !route_permit(&scope))return 1;
    frame[1]=depths;
    frame[2]=save;
    epic_depths_exit_cookie=scope.cookie;
    return 0;
}
