/* Same four receiver filters as Steam. Only audited EGS addresses differ. */
#include "kh02_action_observer_v32.h"
static Kh02DefaultAbilitySnapshot default_abilities;
extern uint32_t Kh02ActionOwnership(uint32_t *);
static uint32_t epic_action_active(void *unused) {
    uint32_t mask;
    (void)unused;
    return GetCurrentThreadId()==owner_thread && armed && !fault && sync_epoch() &&
           Kh02ActionOwnership(&mask);
}
/* The retired development mask setter is not exposed on the EGS channel. */
uint32_t Kh02ActionGatePermit(uint64_t authority) { (void)authority;return 0; }
#define active_flag armed
#define is_active epic_action_active
#include "kh02_action_observer_v32.inc"
#undef is_active
#undef active_flag

#define ACTION_DIAGNOSTIC(name) __declspec(dllexport) uint32_t Kh02EgsAction##name
ACTION_DIAGNOSTIC(RecoveryRaw);ACTION_DIAGNOSTIC(RecoveryAccepted);ACTION_DIAGNOSTIC(RecoveryBlocked);
ACTION_DIAGNOSTIC(CounterRaw);ACTION_DIAGNOSTIC(CounterAccepted);ACTION_DIAGNOSTIC(CounterBlocked);
ACTION_DIAGNOSTIC(BarrierRaw);ACTION_DIAGNOSTIC(BarrierAccepted);ACTION_DIAGNOSTIC(BarrierBlocked);
ACTION_DIAGNOSTIC(CartwheelRaw);ACTION_DIAGNOSTIC(CartwheelAccepted);ACTION_DIAGNOSTIC(CartwheelBlocked);
ACTION_DIAGNOSTIC(TableRejects);ACTION_DIAGNOSTIC(ChainRejects);ACTION_DIAGNOSTIC(Owned);
#undef ACTION_DIAGNOSTIC
static uint32_t action_word(uint64_t value) { return value>UINT32_MAX?UINT32_MAX:(uint32_t)value; }
static void action_publish(void) {
    uint32_t mask=0;
    Kh02ActionOwnership(&mask);Kh02EgsActionOwned=mask;
    uint32_t *raw[]={&Kh02EgsActionRecoveryRaw,&Kh02EgsActionCounterRaw,&Kh02EgsActionBarrierRaw,&Kh02EgsActionCartwheelRaw};
    uint32_t *accepted[]={&Kh02EgsActionRecoveryAccepted,&Kh02EgsActionCounterAccepted,&Kh02EgsActionBarrierAccepted,&Kh02EgsActionCartwheelAccepted};
    uint32_t *blocked[]={&Kh02EgsActionRecoveryBlocked,&Kh02EgsActionCounterBlocked,&Kh02EgsActionBarrierBlocked,&Kh02EgsActionCartwheelBlocked};
    uint64_t table=0,chain=0;
    for(uint32_t i=0;i<4;i++) {
        *raw[i]=action_word(default_abilities.hooks[i].raw);
        *accepted[i]=action_word(default_abilities.hooks[i].reasons[KH02_OBS_ACCEPTED]);
        *blocked[i]=action_word(action_blocked[i]);
        table+=default_abilities.hooks[i].reasons[KH02_OBS_TABLE];
        chain+=default_abilities.hooks[i].reasons[KH02_OBS_CHAIN];
    }
    Kh02EgsActionTableRejects=action_word(table);Kh02EgsActionChainRejects=action_word(chain);
}

/* Installer and assembly thunks are the existing production implementation.
 * Keep trampolines resident after Stop; inactive filters delegate until exit. */
#include "action_install.inc"
