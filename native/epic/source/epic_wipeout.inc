/* Keep the receipt and encounter identity across the native completion callback.
   Recheck both afterward; a despawn in another room or another load earns nothing. */
static void *epic_wipeout_original;
static void __fastcall epic_wipeout(void *receiver,uint64_t group,void *enemy,void *killer) {
    typedef void(__fastcall *Original)(void *,uint64_t,void *,void *);
    unsigned match=0;
    RouteScope scope={0};
    if(GetCurrentThreadId()==owner_thread && receiver && enemy && group && armed && !fault){
        scope=(RouteScope){session.context,Kh02LifecycleEpoch(life),2,
                           session.gate.current.cookie,Kh02LifecycleCurrent(life)};
        if(route_scope_current(&scope) && world_owned(2) && darkside_source_v144(scope.owner)){
            static const wchar_t *names[]={L"dw_08_40_en_Group_DarkSide",
                L"dw_08_42_en_Group_DarkSide",L"dw_08_48_en_Group_DarkSide"};
            for(unsigned i=0;i<3;i++)if(menu_name(names[i],0)==group)match|=1u<<i;
        }
    }
    ((Original)epic_wipeout_original)(receiver,group,enemy,killer);
    if(match && (match==1 || match==2 || match==4) && armed && !fault &&
       scope.owner==session.context && route_scope_current(&scope) &&
       world_owned(2) && darkside_source_v144(scope.owner)){
        if(darkside_cookie_v144!=scope.cookie){
            darkside_cookie_v144=scope.cookie;
            darkside_mask_v144=0;
        }
        darkside_mask_v144|=match;
        local_drop_admit193(&epic_drop_policy,scope.cookie,scope.epoch,++epic_drop_serial,match);
    }
}
