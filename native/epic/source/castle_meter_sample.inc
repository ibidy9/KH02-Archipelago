static int castle_meter_sample(Kh02SessionSample *s, uint64_t epoch) {
    return epoch && progression_sample(s) && epoch==Kh02LifecycleEpoch(life) &&
           !session.stopped && !session.uncertain && !session.gate.busy &&
           s->provider==session.gate.current.provider;
}
static int castle_meter_same(const Kh02SessionSample *s, uint64_t epoch) {
    Kh02SessionSample again;
    return castle_meter_sample(&again,epoch) && !memcmp(s,&again,sizeof(again));
}
