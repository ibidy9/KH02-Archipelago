/* Existing gameplay and UI filters, with audited EGS addresses only. */
#define is_active epic_action_active
#include "kh02_magic_observation_v38.inc"
#include "kh02_magic_predicate_v41.inc"
#include "kh02_menu_gate_v45.inc"
#include "kh02_style_gate_v47.inc"
#include "kh02_meter_projection_v48.h"
#undef is_active

__declspec(dllexport) uint32_t Kh02EgsMagicRaw,Kh02EgsMagicOwned,Kh02EgsMagicTableStatus;
__declspec(dllexport) uint32_t Kh02EgsMagicAccepted[7],Kh02EgsMagicBlocked[7],Kh02EgsMagicRejects[10];
__declspec(dllexport) uint32_t Kh02EgsSpellweaverOwned,Kh02EgsStyleAccepted,Kh02EgsStyleBlocked;
__declspec(dllexport) uint32_t Kh02EgsMagicMenuAccepted,Kh02EgsMagicMenuBlocked;
__declspec(dllexport) uint32_t Kh02EgsMeterStatus,Kh02EgsMeterBefore,Kh02EgsMeterAfter;
static int magic_meter_write(void *unused,uint64_t at,const void *data,uint32_t size) {
    return size==1 && progression_write(unused,at,data,size);
}
static void magic_reconcile(void) {
    uint32_t spells=0,style=0;Kh02SessionSample sample;
    if(!progression_sample(&sample) || !epic_action_active(NULL) || !session.context || !session.world ||
       !session.gate.current.observation || !Kh02MagicOwnership(&spells) || !Kh02StyleOwnership(&style))return;
    if((spells&42)||style) {
        Kh02MeterProjection out;
        uint32_t status=Kh02MeterProject(read_local,magic_meter_write,NULL,session.world,session.context,&out);
        Kh02EgsMeterStatus=status;Kh02EgsMeterBefore=out.before;Kh02EgsMeterAfter=out.after;
        if(status==KH02_GATE_UNCERTAIN){InterlockedExchange(&fault,1);InterlockedExchange(&armed,0);}
    }
}
static void magic_publish(void) {
    Kh02MagicObservation table;
    Kh02EgsMagicTableStatus=Kh02GrantOwnerMagicObservation(&table);
    Kh02MagicOwnership(&Kh02EgsMagicOwned);Kh02StyleOwnership(&Kh02EgsSpellweaverOwned);
    Kh02EgsMagicRaw=action_word(magic_predicate.raw);
    for(uint32_t i=0;i<7;i++) {
        Kh02EgsMagicAccepted[i]=action_word(magic_predicate.accepted[i]);
        Kh02EgsMagicBlocked[i]=action_word(magic_predicate.blocked[i]);
    }
    for(uint32_t i=0;i<10;i++)Kh02EgsMagicRejects[i]=action_word(magic_predicate.reasons[i]);
    Kh02EgsStyleAccepted=action_word(style_gate.accepted[0]+style_gate.accepted[1]);
    Kh02EgsStyleBlocked=action_word(style_gate.blocked[0]+style_gate.blocked[1]);
    uint64_t accepted=0,blocked=0;
    for(uint32_t c=0;c<7;c++)for(uint32_t i=0;i<7;i++) {
        accepted+=menu_observation.accepted[c][i];blocked+=menu_observation.blocked[c][i];
    }
    Kh02EgsMagicMenuAccepted=action_word(accepted);Kh02EgsMagicMenuBlocked=action_word(blocked);
}
#include "magic_install.inc"
