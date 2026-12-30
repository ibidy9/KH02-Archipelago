/* Isolated storage-lab adapter. Not an AP gameplay owner or delivery runtime. */
#ifndef EGS_FOREST_ADAPTER_H
#define EGS_FOREST_ADAPTER_H
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "kh02_start_plan_v55.h"

typedef struct ForestEvidence {
    uint32_t version,size,installed,fresh_calls,armed,route_calls,redirects,refused;
    uint32_t reason,phase,thread,reserved;
    uint64_t owner,caller;
    uint32_t story_a,story_b;
} ForestEvidence;

typedef struct ForestAdapter {
    uintptr_t base;
    uint64_t cookie;
    Kh02StartPlan plan;
    ForestEvidence evidence;
    int spent;
    int (*read)(uintptr_t,void*,size_t);
    int (*write)(uintptr_t,const void*,size_t);
    uint64_t (*name)(const wchar_t*,int);
    int (*authorized)(void);
    uint32_t (*thread)(void);
} ForestAdapter;

static int forest_records(ForestAdapter *a, uintptr_t owner, uint32_t *sa,uint32_t *sb) {
    uintptr_t table=0,methods[2]={0};
    char ma[32],mb[32];
    static const char intro[]="/Game/Levels/dw/dw_58/dw_58";
    if(owner<0x10000 || owner>0x7fffffffffffULL-0x8000 || (owner&7)) return 0;
    return a->read(owner,&table,8) && table==a->base+0x36bf228 &&
        a->read(table+0x390,methods,16) && methods[0]==a->base+0x447b30 &&
        methods[1]==a->base+0x453c20 && a->read(owner+0x3338,sa,4) &&
        a->read(owner+0x7060,sb,4) && a->read(owner+0x384c,ma,32) &&
        a->read(owner+0x7574,mb,32) && !memcmp(ma,intro,sizeof(intro)) &&
        !memcmp(mb,intro,sizeof(intro));
}

static int forest_route(ForestAdapter *a,uintptr_t owner,uintptr_t caller,uint64_t *map,uint64_t *spawn) {
    Kh02StartRequest q={0}; Kh02StartDecision d;
    uint32_t sa=0,sb=0,story=280,zero=0;
    if(!a->plan.phase || a->plan.phase==3) return 0;
    a->evidence.route_calls++; a->evidence.caller=caller-a->base;
    q.owner=owner; q.cookie=a->cookie; q.epoch=1; q.thread=a->thread();
    q.map=*map; q.spawn=*spawn;
    /* Translate only the two independently audited EGS callers into the
       unchanged Steam decision component's identities. */
    q.caller=caller==a->base+0x4591ea ? 0x45932a :
             caller==a->base+0x43ecb3 ? 0x43eca3 : 0;
    q.authorized=a->authorized() && owner==a->plan.owner && q.thread==a->plan.thread;
    if(!q.authorized) { a->plan.phase=3; a->evidence.reason=3; goto refused; }
    q.records_verified=forest_records(a,owner,&q.primary_story,&q.checkpoint_story);
    if(!q.records_verified || q.primary_story || q.checkpoint_story) {
        a->plan.phase=3; a->evidence.reason=4; goto refused;
    }
    if(a->plan.phase==1) {
        unsigned char bytes[256],other[256]; wchar_t text[256]; unsigned i;
        q.intro_map=a->name(L"/Game/Levels/dw/dw_58/dw_58",0);
        if(a->read(owner+0x394c,bytes,256) && a->read(owner+0x7674,other,256) &&
           !memcmp(bytes,other,256)) {
            for(i=0;i<256;i++) {
                if(bytes[i]>127) break;
                text[i]=bytes[i];
                if(!bytes[i]) { if(i) q.intro_spawn=a->name(text,0); break; }
            }
        }
    } else {
        q.road_map=a->name(L"/Game/Levels/dw/dw_01/dw_01",0);
        q.road_spawn=a->name(L"dw_01_Lv_Start_01",0);
        q.depths_map=a->name(L"/Game/Levels/dw/dw_08/dw_08",1);
        q.depths_spawn=a->name(L"dw_08_Lv_Start_01",1);
    }
    if(!Kh02StartDecide(&a->plan,&q,&d)) {
        if(a->plan.phase==2) { a->evidence.phase=2; return 0; }
        a->evidence.reason=5; goto refused;
    }
    if(!a->authorized() || !forest_records(a,owner,&sa,&sb) || sa || sb) {
        a->evidence.reason=6; goto refused;
    }
    if(a->write(owner+0x3338,&story,4) && a->write(owner+0x7060,&story,4) &&
       forest_records(a,owner,&sa,&sb) && sa==280 && sb==280) {
        *map=d.map; *spawn=d.spawn; a->evidence.redirects++;
        a->evidence.story_a=sa; a->evidence.story_b=sb; a->evidence.phase=3;
        return 1;
    }
    /* Both writes are attempted on rollback, even if the first fails. */
    int ra=a->write(owner+0x3338,&zero,4), rb=a->write(owner+0x7060,&zero,4);
    a->evidence.reason=(!ra || !rb || !forest_records(a,owner,&sa,&sb) || sa || sb) ? 8 : 7;
refused:
    a->evidence.refused++; a->evidence.phase=a->plan.phase;
    return a->evidence.reason==8 ? -1 : 0;
}
#endif
