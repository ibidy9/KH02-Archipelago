static const wchar_t *opening_map(void) {
    static const wchar_t *maps[]={L"/Game/Levels/dw/dw_01/dw_01",L"/Game/Levels/dw/dw_59/dw_59",L"/Game/Levels/dw/dw_08/dw_08",L"/Game/Levels/dw/dw_09/dw_09"};
    return maps[Kh02EpicStartingWorld()];
}
static const wchar_t *opening_spawn(void) {
    static const wchar_t *spawns[]={L"dw_01_Lv_Start_01",L"dw_59_Lv_Start_01",L"dw_08_Lv_Start_01",L"dw_09_Lv_Start_01"};
    return spawns[Kh02EpicStartingWorld()];
}
static unsigned opening_story(void) {
    static const unsigned stages[]={0,200,280,360};
    return stages[Kh02EpicStartingWorld()];
}
#include "forest_adapter.h"
static ForestAdapter new_game;
static int waiting_for_first_ww_hub;

/* dw_59 plays the opening before Aqua arrives in the playable dw_03 hub.
   Keep the pending notice intact until the hub and its normal UI are ready. */
static int epic_opening_notice_ready(uintptr_t owner) {
    if (!waiting_for_first_ww_hub) return 1;
    char map[32];
    if (!read_local(NULL, owner+0x384c, map, sizeof(map)) ||
        strncmp(map, "/Game/Levels/dw/dw_03/dw_03", sizeof(map))) return 0;
    waiting_for_first_ww_hub=0;
    return 1;
}
extern int Kh02EpicStorageCurrent(void);
static int new_read(uintptr_t p,void *out,size_t n){return read_local(NULL,p,out,(uint32_t)n);}
static int new_write(uintptr_t p,const void *data,size_t n){
    SIZE_T wrote=0;
    return Kh02EpicStorageCurrent() && WriteProcessMemory(GetCurrentProcess(),(void*)p,data,n,&wrote) && wrote==n;
}
static unsigned new_thread(void){return GetCurrentThreadId();}
void Kh02StartFreshCandidate(uintptr_t context){
    if(Kh02EpicStartingWorld()==0)return; /* Main Road uses the native opening. */
    /* The authenticated fresh copy calls here before the lifecycle publishes its owner.
       Bind the route to that copy. Check the published owner before redirecting travel. */
    if(new_game.spent++ || !Kh02EpicStorageCurrent())return;
    waiting_for_first_ww_hub=(Kh02EpicStartingWorld()==1);
    new_game.base=game.base;new_game.cookie=session.gate.current.cookie;
    new_game.authorized=Kh02EpicStorageCurrent;new_game.name=menu_name;
    new_game.read=new_read;new_game.write=new_write;new_game.thread=new_thread;
    uint32_t primary=0,checkpoint=0;
    if(!forest_records(&new_game,context,&primary,&checkpoint) || primary || checkpoint ||
       !Kh02StartBind(&new_game.plan,context,new_game.cookie,1,GetCurrentThreadId())){
        InterlockedExchange(&fault,1);
        InterlockedExchange(&armed,0);
    }
}
static int epic_fresh_opening(uint64_t *frame,uintptr_t caller){
    if(!new_game.plan.phase || new_game.plan.phase==3)return 0;
    if(!Kh02LifecycleCurrent(life))return -1;
    int result=forest_route(&new_game,frame[0],caller,&frame[1],&frame[2]);
    if(result<0){InterlockedExchange(&fault,1);InterlockedExchange(&armed,0);return -1;}
    if(result==1 && Kh02EpicStartingWorld()==WORLD_WITHIN150){
        opening=(RouteScope){frame[0],Kh02LifecycleEpoch(life),WORLD_WITHIN150,session.gate.current.cookie,Kh02LifecycleCurrent(life)};
    }
    return result;
}

#ifdef KH02_FRESH_SETUP_SELFTEST
__declspec(dllexport) uint32_t Kh02EpicFreshRoutePhase(void){return new_game.plan.phase;}
#endif
