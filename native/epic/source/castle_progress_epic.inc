/* The Steam progress wire format. This stage reports persistent Castle
   switches; encounter and exit witnesses are not supplied by this reader. */
#include "popup_ready_v273.h"
#if 1 /* unified encounter witness */
#include "rush_witness_v162.h"
static RushWitness162 epic_rush;
#endif
#if 1 /* unified exit witness */
static uint64_t epic_depths_exit_cookie,exit_cookie_v132,exit_hits_v132,darkside_cookie_v144;
static uint32_t exit_mask_v132,exit_reason_v132,darkside_mask_v144;
#endif
typedef struct {
    uint64_t cookie,epoch,load,owner;
    uint32_t admitted,reserved;
    unsigned char header[64],switches[8];
    uint32_t exits,exit_reason;
    uint64_t exit_hits;
    uint32_t darksides,darkside_reason;
    uint64_t darkside_hits;
    uint32_t rush,rush_reason;
    uint64_t rush_hits;
    uint32_t level,level_reserved;
} EpicProgressReply;
_Static_assert(sizeof(EpicProgressReply)==168,"Steam progress ABI");

static int castle_progress_fields(const Kh02SessionSample *s,EpicProgressReply *r) {
    return read_local(NULL,s->context+0x538,r->header,sizeof(r->header)) &&
           read_local(NULL,s->context+0x3538,r->switches,sizeof(r->switches)) &&
           read_local(NULL,s->attributes+0x40,&r->level,4) && r->level>=50 && r->level<=99;
}
static uint32_t castle_progress_reply(void *raw,uint32_t capacity,uint32_t *written,
                                      const Kh02SessionSample *s,uint64_t epoch,uint64_t cookie) {
    EpicProgressReply first={0},second={0};
    Kh02SessionSample again;
    if(capacity<sizeof(first) || !popup_ready273(read_local,NULL,game.base,s->context) ||
       !castle_progress_fields(s,&first) || !castle_progress_fields(s,&second) ||
       memcmp(&first,&second,sizeof(first)) || !progression_sample(&again) ||
       memcmp(s,&again,sizeof(again)) || epoch!=Kh02LifecycleEpoch(life) || !active(NULL))
        return 2;
    first.cookie=cookie;
    first.epoch=first.load=epoch;
    first.owner=s->context;
    first.admitted=1;
#if 1 /* unified exit witness */
    if(epic_depths_exit_cookie==cookie)first.exits=8;
    if(exit_cookie_v132==cookie)first.exits|=exit_mask_v132;
    first.exit_reason=exit_reason_v132;
    first.exit_hits=exit_hits_v132;
    if(darkside_cookie_v144==cookie)first.darksides=darkside_mask_v144;
#endif
#if 1 /* unified encounter witness */
    if(epic_rush.cookie==cookie)first.rush=epic_rush.mask;
    if(first.switches[6]&1)first.rush|=16;
    first.rush_reason=epic_rush.reason;
    first.rush_hits=epic_rush.hits;
#endif
    memcpy(raw,&first,sizeof(first));
    *written=sizeof(first);
    return 1;
}
