extern unsigned Kh02EpicStartingWorld(void);
/* This test seed starts in Forest. Additional destinations require AP history. */
extern uint32_t Kh02EpicTravelWorlds(uint32_t *);
static int world_owned(unsigned world) {
    uint32_t mask;
    return world < 4 && Kh02EpicTravelWorlds(&mask) && (world == Kh02EpicStartingWorld() || (mask & (1u << world)));
}
static uint64_t menu_name(const wchar_t *text,int add) {
    typedef uint64_t *(__fastcall *Fn)(uint64_t *,const wchar_t *,int);
    uint64_t name=0;
    if(GetCurrentThreadId()!=owner_thread || !armed || fault)return 0;
    return ((Fn)(game.base+0xb74aa0))(&name,text,add)==&name?name:0;
}
static int menu_root150(uint64_t owner) {
    uint64_t root,instance,current;
    return read_local(NULL,game.base+0x47de250,&root,8) && root &&
           read_local(NULL,root+0x230,&instance,8) && instance &&
           read_local(NULL,instance+0x50,&current,8) && current==owner;
}
#define start_name menu_name
#define Kh02MenuWorldOwnedV150 world_owned
#define active_flag armed
#define busy progression_busy
#define Kh02ControlledStartAuthorized() world_owned(Kh02EpicStartingWorld())
static void menu_begin213(uint64_t,uint64_t,uint32_t,uint32_t);
static void menu_end213(uint64_t,uint32_t);
#define Kh02OpeningTraceStart(a,b,c,d,e) ((void)(b),(void)(e))
#include "menu_visibility_epic.inc"
#include "menu_order_epic.inc"
#undef busy
#undef start_name
#include "menu_world_v150.h"
#include "menu_return_v215.h"
#include "menu_ww_return_v231.h"
#include "menu_depths_v146.h"
#include "menu_local_return_v235.h"
typedef struct {uint64_t owner,epoch;unsigned world;uint64_t cookie;Kh02ReceiptOwner *receipt;} RouteScope;
static RouteScope opening;
static void epic_menu_trace(uint32_t kind,uint32_t status,uint64_t map,uint64_t spawn) {
    ResourceRow210 row={0};
    row.kind=kind;row.status=status;row.map=map;row.spawn=spawn;
    resource_record210(&row);
}
#include "kh02_restore_snapshot_candidate.h"
static int route_scope_current(const RouteScope *r) {
    Kh02RestoreSnapshot snapshot;
    return GetCurrentThreadId()==owner_thread && r->epoch && seen_epoch==r->epoch &&
           r->cookie && session.gate.current.cookie==r->cookie && r->receipt &&
           Kh02LifecycleCurrent(life)==r->receipt && Kh02ReceiptOwnerCheck(r->receipt)==KH02_MEMBER_OK &&
           Kh02RestoreSnapshotRead(read_local,NULL,game.base,r->owner,&snapshot)==KH02_RESTORE_OK;
}
static int route_permit(void *raw) {
    RouteScope *r=raw;
    /* A save/menu can invalidate the transient player sample. The route
       still carries the current game-instance owner. Revalidate it against
       the live root and receipt before accepting an absent sample. */
    int context_ok=session.context==r->owner ||
        (!session.context && (r->world==2 || r->world==WORLD_DEPTHS150) && route_scope_current(r));
    return armed && !fault && !flight && !progression_busy && context_ok &&
        r->epoch==Kh02LifecycleEpoch(life) && world_owned(r->world) && menu_root150(r->owner) &&
        (r->world!=WORLD_DEPTHS150 || route_scope_current(r));
}
static int route_write(void *raw,uint64_t address,const void *data,uint32_t size) {
    SIZE_T wrote;
    return route_permit(raw) && WriteProcessMemory(GetCurrentProcess(),(void*)address,data,size,&wrote) && wrote==size;
}
#include "menu_music_epic.inc"
#include "castle_ready_epic.inc"
#ifdef KH02_EGS_TIDE_LAB
#include "locked_depths_exit.inc"
#include "tide_epic.inc"
#endif
static void epic_castle_stage(void) {
#ifdef KH02_EGS_TIDE_LAB
    TideChoiceServiceV87();
    Kh02GoalObservationService();
#endif
    if(!opening.owner || opening.world!=WORLD_CASTLE150 || GetCurrentThreadId()!=owner_thread)return;
    RouteScope r=opening;
    if(r.epoch!=Kh02LifecycleEpoch(life) || r.cookie!=session.gate.current.cookie){
        opening.owner=0;
        return;
    }
    if(!route_permit(&r) || !route_scope_current(&r) || !menu_castle_ready161(r.owner))return;
    opening.owner=0;
    int result=menu_prepare150(read_local,route_write,route_permit,&r,r.owner,CASTLE_GEARS150,1);
    epic_menu_trace(13,result,menu_reason157,0);
    if(result==3){InterlockedExchange(&fault,1);InterlockedExchange(&armed,0);}
}
#ifdef KH02_EGS_LOCKED_DEPTHS
#include "locked_depths_exit.inc"
#endif
#include "epic_exits.inc"
#include "epic_darkside_source.inc"
#include "epic_wipeout.inc"
#include "epic_bonus.inc"
#include "epic_bonus_drops.inc"

#include "epic_mirror.inc"
#include "fresh_opening.inc"
uint32_t epic_route_filter(uint64_t *f,uintptr_t caller) {
    int redirected=epic_fresh_opening(f,caller);
    if(redirected)return redirected<0;
    exit_observe_v132(f,caller);
#ifdef KH02_EGS_LOCKED_DEPTHS
    if(caller==game.base+0x563845)return epic_locked_depths_exit(f);
#endif
#ifdef KH02_EGS_TIDE_LAB
    if(caller==game.base+0x563845)return epic_tide_prompt(f);
#endif
    if(caller!=game.base+0x5c88eb || f[3]!=1)return 0;
    RouteScope r={f[0],Kh02LifecycleEpoch(life),1,session.gate.current.cookie,Kh02LifecycleCurrent(life)};
    int result=1;
    int handled=1;
    opening.owner=0;
    int castle_open=f[1]==menu_name(L"/Game/Levels/dw/dw_01/dw_01",1) &&
                   f[2]==menu_name(L"dw_01_Lv_Start_01",1);
    if(castle_open || (f[1]==menu_name(L"/Game/Levels/dw/dw_59/dw_59",1) &&
                      f[2]==menu_name(L"dw_59_Lv_Start_01",1))){
        r.world=castle_open?WORLD_CASTLE150:WORLD_WITHIN150;
        result=menu_prepare150(read_local,route_write,route_permit,&r,r.owner,r.world,0);
        if(result==1) {
            opening=r;
            epic_menu_trace(9,menu_music219(game.base,r.world,1,route_permit(&r)),f[1],f[2]);
        }
    } else if(f[1]==menu_name(L"/Game/Levels/dw/dw_07/dw_07",1) &&
              f[2]==menu_name(L"dw_07_Lv_Start_01",1)){
        r.world=WORLD_WITHIN150;
        if(!route_scope_current(&r) || !menu_phantom_ready214(r.owner+0x3330))return 1;
        result=menu_prepare214(read_local,route_write,route_permit,&r,r.owner,2,0);
    } else if(f[1]==menu_name(L"/Game/Levels/dw/dw_02/dw_02",1) &&
              f[2]==menu_name(L"dw_02_Lv_Retry_01",1)){
        r.world=WORLD_CASTLE150;
        if(!route_scope_current(&r) || !menu_boss_ready239(r.owner+0x3330,4))return 1;
        result=menu_prepare214(read_local,route_write,route_permit,&r,r.owner,3,0);
    } else if(f[1]==menu_name(L"/Game/Levels/dw/dw_02/dw_02",1) &&
              f[2]==menu_name(L"dw_02_Lv_Save_01",1)){
        uint32_t bit;
        r.world=WORLD_CASTLE150;
        if(!menu_save_bit214(L"dw_02_Lv_Save_01",&bit) || !route_scope_current(&r))return 1;
        result=menu_local_return235(read_local,route_write,route_permit,&r,r.owner,bit,r.world);
    } else if(f[1]==menu_name(L"/Game/Levels/dw/dw_09/dw_09",1)){
        r.world=WORLD_DEPTHS150;
        if(f[2]==menu_name(L"dw_09_Lv_Start_01",1)){
            result=menu_prepare146(read_local,route_write,route_permit,&r,r.owner);
        } else if(f[2]==menu_name(L"dw_09_Lv_Save_01",1)){
            uint32_t bit;
            if(!menu_save_bit214(L"dw_09_Lv_Save_01",&bit))return 1;
            result=menu_local_return235(read_local,route_write,route_permit,&r,r.owner,bit,r.world);
        } else handled=0;
    } else if(f[1]==menu_name(L"/Game/Levels/dw/dw_08/dw_08",1)){
        uint32_t bits[3];const wchar_t *names[]={L"dw_08_Lv_Save_01",L"dw_08_Lv_Save_02",L"dw_08_Lv_Save_03"};
        r.world=2;
        for(unsigned i=0;i<3;i++)if(!menu_save_bit214(names[i],bits+i))return 1;
        if(bits[0]==bits[1] || bits[0]==bits[2] || bits[1]==bits[2])return 1;
        if(f[2]==menu_name(L"dw_08_Lv_Autosave_06",1)){
            if(!route_scope_current(&r) || !menu_forest_ready214(r.owner+0x3330,1,0))return 1;
            result=menu_rail_return215(read_local,route_write,route_permit,&r,r.owner,bits);
        } else if(f[2]==menu_name(L"dw_08_Lv_Retry_02",1)){
            if(!route_scope_current(&r) || !menu_boss_ready239(r.owner+0x3330,32))return 1;
            result=menu_prepare214(read_local,route_write,route_permit,&r,r.owner,4,0);
        } else if(f[2]==menu_name(L"dw_08_Lv_Start_01",1))
            result=menu_prepare214(read_local,route_write,route_permit,&r,r.owner,0,bits[1]|bits[2]);
        else {
            handled=0;
            for(unsigned i=0;i<3;i++)if(f[2]==menu_name(names[i],1)){
                handled=1;
                result=menu_return215(read_local,route_write,route_permit,&r,r.owner,i,bits);
                break;
            }
        }
    } else if(f[1]==menu_name(L"/Game/Levels/dw/dw_03/dw_03",1) && f[2]==menu_name(L"dw_03_Lv_Save_01",1)){
        uint32_t bit;
        if(!menu_save_bit214(L"dw_03_Lv_Save_01",&bit))return 1;
        result=menu_ww_return231(read_local,route_write,route_permit,&r,r.owner,bit);
    }
    else handled=0;
    if(handled && result==0) {
        MenuPair149 state;
        unsigned reason=(!route_permit(&r)?1u:0u);
        if(menu_read149(read_local,NULL,r.owner,&state)) {
            if(!menu_story_pair157(state.story,state.map[0]))reason|=2;
            if(!menu_switch_pair232(state.switches,state.story,state.map[0]))reason|=4;
            if(memcmp(state.map[0],state.map[1],32))reason|=8;
            /* A clean refusal has made no writes. At a completed Forest
               save, an ordinary Path's End return lets the game's menu
               transition finish. Never do this after a write failure. */
            if(r.world==2 && route_scope_current(&r) && menu_root150(r.owner) && world_owned(2) &&
               !strncmp(state.map[0],"/Game/Levels/dw/dw_08/dw_08",32) &&
               state.story[0]==350 && (state.switches[0][5]&32) &&
               (f[2]==menu_name(L"dw_08_Lv_Start_01",1) || f[2]==menu_name(L"dw_08_Lv_Retry_02",1))) {
                uint32_t end_bit;
                uint64_t end=menu_name(L"dw_08_Lv_Save_03",1);
                if(end && menu_save_bit214(L"dw_08_Lv_Save_03",&end_bit) &&
                   (state.discovery[0]&end_bit)) {
                    epic_menu_trace(12,reason,f[1],f[2]);
                    f[2]=end;
                    return 0;
                }
            }
            if(r.world==WORLD_DEPTHS150) {
                if(!route_scope_current(&r))reason|=16;
                if(!session.context)reason|=32;
                if(!(state.switches[0][5]&0x40) || !(state.switches[1][5]&0x40))reason|=64;
                epic_menu_trace(14,reason,((uint64_t)state.discovery[0]<<32)|state.discovery[1],
                    ((uint64_t)state.switches[0][2]<<24)|((uint64_t)state.switches[1][2]<<16)|
                    ((uint64_t)state.switches[0][3]<<8)|state.switches[1][3]);
            }
            epic_menu_trace(11,reason,((uint64_t)state.story[0]<<32)|state.story[1],
                ((uint64_t)state.switches[0][5]<<8)|state.switches[1][5]);
        }
    }
    epic_menu_trace(handled?7:10,result,f[1],f[2]);
    if(result==3){InterlockedExchange(&fault,1);InterlockedExchange(&armed,0);}
    return result!=1;
}
#if 1 /* unified encounter witness */
#include "rush_epic.inc"
#endif
static void *remote_original;
static uint8_t __fastcall epic_remote(void *context,uint64_t event) {
#if 1 /* unified encounter witness */
    epic_rush_event(event);
#endif
    if(opening.owner && opening.world==WORLD_WITHIN150 && GetCurrentThreadId()==owner_thread && armed && !fault &&
       event==menu_name(L"dw_50_gameflow_Evt_cutscene_dw50_dw015_Movie",0)){
        RouteScope r=opening;opening.owner=0;
        uint32_t story;char map[32];
        if(r.epoch==Kh02LifecycleEpoch(life) && world_owned(1) && menu_root150(r.owner) &&
           read_local(NULL,r.owner+0x3338,&story,4) && story==200 &&
           read_local(NULL,r.owner+0x384c,map,32) && !memcmp(map,"/Game/Levels/dw/dw_59/dw_59",26))
        {
            epic_menu_trace(8,1,event,0);
            ((void(__fastcall*)(void))(game.base+0x459400))();
        }
    }
    return ((uint8_t(__fastcall*)(void*,uint64_t))remote_original)(context,event);
}
extern unsigned Kh02EpicXpHalves(void);
static uint32_t xp_halves185;
#include "xp_observer_v179.inc"
static int epic_death_install(uintptr_t);
static int epic_mickey_install(uintptr_t);
static Entry menu_entries[15];
static uint32_t zodiac_event_guard(void) {
    const Entry *entry=&menu_entries[2];
    unsigned char observed[19];
    return active(NULL) && entry->owned && entry->size==sizeof(observed) &&
           entry->target==(unsigned char*)(game.base+0x438880) &&
           read_local(NULL,(uintptr_t)entry->target,observed,sizeof(observed)) &&
           !memcmp(observed,entry->patch,sizeof(observed));
}
static uint32_t epic_menu_install(uintptr_t base){
    static const unsigned char remote[]={0x48,0x89,0x5c,0x24,0x20,0x55,0x48,0x83,0xec,0x20,0x48,0x8b,0xda,0x41,0xb8,1,0,0,0};
    uint32_t status=install(menu_entries,(void*)(base+0x57bc30),menu_predicate_prefix151,15,menu_predicate151,&menu_predicate_trampoline151);
    if(status==KH02_OK)status=install(menu_entries+1,(void*)(base+0x435c50),menu_discovery_prefix151,14,kh02_menu_discovery_thunk151,&menu_discovery_unused151);
    if(status==KH02_OK)status=install(menu_entries+2,(void*)(base+0x438880),remote,19,epic_remote,&remote_original);
    if(status==KH02_OK)status=install(menu_entries+3,(void*)(base+0x5cf95a),menu_order_prefix213,18,kh02_menu_order_thunk213,&kh02_menu_order_trampoline213);
    kh02_menu_seen_resume213=(void*)(base+0x5d231a);
    if(status==KH02_OK)status=install(menu_entries+4,(void*)(base+0x5d230c),menu_seen_prefix213,14,kh02_menu_seen_thunk213,&menu_seen_unused213);
#ifdef KH02_EGS_TIDE_LAB
    if(status==KH02_OK && !confirm_init_v86())return KH02_MEMBER_REFUSED;
    if(status==KH02_OK)status=install(menu_entries+5,(void*)(base+0x5bc3a0),confirm_open_prefix,14,confirm_open_v86,&confirm_open_trampoline);
    if(status==KH02_OK)status=install(menu_entries+6,(void*)(base+0x5ae390),confirm_event_prefix,15,confirm_event_v86,&confirm_event_trampoline);
    if(status==KH02_OK)status=install(menu_entries+7,(void*)(base+0x5aad70),confirm_phase_prefix,15,confirm_phase_v86,&confirm_phase_trampoline);
#endif
    static const unsigned char wipeout_prefix[]={0x4c,0x89,0x4c,0x24,0x20,0x4c,0x89,0x44,0x24,0x18,0x48,0x89,0x54,0x24,0x10};
    if(status==KH02_OK)status=install(menu_entries+8,(void*)(base+0x94e1a0),wipeout_prefix,15,epic_wipeout,&epic_wipeout_original);
    static const unsigned char query_prefix[]={0x48,0x89,0x5c,0x24,8,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x20};
    if(status==KH02_OK)status=install(menu_entries+9,(void*)(base+0x85a550),query_prefix,15,epic_relic_query,&epic_relic_query_original);
    xp_halves185=Kh02EpicXpHalves();
    if(status==KH02_OK && xp_halves185!=2){
        if(!xp_init179())return KH02_MEMBER_REFUSED;
        xp_trace179->reserved=(LONG)xp_halves185;
        status=xp_install179(menu_entries+10,(unsigned char*)(base+0x42b200));
    }
    if(status==KH02_OK)status=epic_death_install(base);
    if(status==KH02_OK)status=epic_mickey_install(base);
    if (status == KH02_OK)
        status = install(menu_entries+13, (void*)(base+0x446e20), stat_award_prefix_v108, 14,
                         stat_award_observe_v108, &stat_award_trampoline_v108);
    if (status == KH02_OK)
        status = install(menu_entries+14, (void*)(base+0x42bc40), stat_rebuild_prefix_v108, 17,
                         stat_rebuild_observe_v108, &stat_rebuild_trampoline_v108);
    return status;
}

