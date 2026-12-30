/* Used only in the sealed Demon Tide / twelve zodiac acceptance build. */
extern uint32_t Kh02EpicGoalAccess(uint32_t *mask);
#define zodiac_read(a,b,n) read_local(NULL,a,b,n)
/* A victory can occur between client commands. Validate the persistent
   gameplay lease here, as the EGS movement and world policies do. */
static int tide_observation_active(void *unused) {
    (void)unused;
    return GetCurrentThreadId()==owner_thread && armed && !fault &&
           session.context && menu_root150(session.context) && world_owned(WORLD_DEPTHS150);
}
#define is_active tide_observation_active
#define busy progression_busy
static int goal_route_context(uint64_t owner) {
    uint32_t story;
    char map[32];
    return menu_root150(owner) && read_local(NULL,owner+0x3338,&story,4) && story==410 &&
           read_local(NULL,owner+0x384c,map,32) && !strncmp(map,"/Game/Levels/dw/dw_09/dw_09",32);
}
static int Kh02AcceptedGoalAccessV80(uint32_t *mask) {
    return Kh02EpicGoalAccess(mask) && (*mask&1);
}
static struct {uint64_t tide_map,tide_spawn,depths_map,save_spawn;} goal_names;
#include "tide_choice_epic.inc"
#include "confirm_epic.inc"
#include "goal_publication_v72.inc"
#undef busy
static uint32_t epic_tide_prompt(uint64_t *frame) {
    if(!frame || GetCurrentThreadId()!=owner_thread)return 1;
    goal_names.tide_map=menu_name(L"/Game/Levels/dw/dw_10/dw_10",1);
    goal_names.tide_spawn=menu_name(L"dw_10_Lv_Start_01",1);
    if(!goal_names.tide_map || !goal_names.tide_spawn ||
       frame[1]!=goal_names.tide_map || frame[2]!=goal_names.tide_spawn)return 0;
    if(tide_choice.state)return 1;
    goal_names.depths_map=menu_name(L"/Game/Levels/dw/dw_09/dw_09",1);
    goal_names.save_spawn=menu_name(L"dw_09_Lv_Save_01",1);
    RouteScope s={frame[0],Kh02LifecycleEpoch(life),WORLD_DEPTHS150,session.gate.current.cookie,Kh02LifecycleCurrent(life)};
    uint32_t mask;
    if(route_permit(&s) && goal_route_context(s.owner) && goal_names.depths_map &&
       goal_names.save_spawn && Kh02AcceptedGoalAccessV80(&mask))
        { epic_depths_exit_cookie=s.cookie; tide_choice_begin(frame,s.epoch); }
    else return epic_locked_depths_exit(frame);
    return 1;
}
