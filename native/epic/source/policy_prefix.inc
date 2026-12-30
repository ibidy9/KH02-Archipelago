#include "kh02_difficulty_observation.h"
#include "kh02_difficulty_pending_candidate.h"
static void difficulty_snapshot(void *);
static void difficulty_after_load(unsigned char);
static uint32_t difficulty_bind(uint64_t,uint64_t,const unsigned char *);
static uint32_t difficulty_command(void *);
static uint32_t trap_command242(void *);
extern unsigned Kh02EpicDeathEnabled(void);
static uint32_t death_command249(void *);
#include "kh02_policy_command_candidate.h"
static uint32_t epic_notice_command(void *);
static uint32_t epic_chest_command(void *);
extern uint32_t Kh02EpicChecksStop(void);
#define KH02_CONTROLLED_BEFORE_STOP() Kh02EpicChecksStop()
static uint32_t epic_policy_setup(uint32_t);
static uint32_t epic_policy_command(void *);
#define KH02_CONTROLLED_AFTER_SETUP(value) epic_policy_setup(value)
#define KH02_CONTROLLED_EXTRA_COMMAND(block, command, status, handled) \
    do { if ((command)==15) { (handled)=1; (status)=death_command249(block); } else if ((command)==14) { (handled)=1; (status)=trap_command242(block); } else if ((command)==7) { (handled)=1; (status)=difficulty_command(block); } else if ((command)==10) { (handled)=1; (status)=epic_notice_command(block); } else if ((command)==6) { (handled)=1; (status)=epic_policy_command(block); } else if ((command)==11) { (handled)=1; (status)=epic_chest_command(block); } } while(0)
