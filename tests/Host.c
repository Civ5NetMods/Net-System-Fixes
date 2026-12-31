// Standalone x86 Lua host. No game process, Steam, or game memory.
#include "Paths.h"
#include "ModuleRuntime.h"
#include "Hooks.h"
#include "C5MLCompatibility.h"
static int c5mlValidTarget(const C5MLHook *h){return *h->entry==h->original;}
static int c5mlExchange(void **p,void *from,void *to){
    return __atomic_compare_exchange_n(p,&from,to,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
}
#define C5ML_VALID_BRIDGE(h,bridge) (*(h)->entry==(bridge))
#include "HookSlots.h"
static int banFilter(C5MLCall *f){f->args[1]=0;f->args[2]=0;return 0;}
typedef unsigned U;
__declspec(dllimport) void *__stdcall LoadLibraryW(const unsigned short *);
__declspec(dllimport) void *__stdcall GetModuleHandleW(const unsigned short *);
__declspec(dllimport) void *__stdcall GetProcAddress(void *,const char *);
__declspec(dllimport) int __stdcall FreeLibrary(void *);
int _fltused=0;
static C5MLRuntime rt=C5ML_RUNTIME_INIT;
static C5MLBindings bindings;
static unsigned char image[0x2600000] __attribute__((aligned(16)));
static U *const indexWord=(U *)(image+0x1483800);
static U *const buffer=(U *)(image+0x1484480);
static unsigned char *core;
// Exercise the loader's real dispatch without calling the synthetic EXE slot.
static int invokeTimer(C5MLCall *call){
    C5MLBatch batch;
    int handled=c5mlBefore(routes,call,&batch);
    c5mlAfter(routes,call,&batch,handled);
    return handled;
}
static int send(unsigned bits){
    C5MLCall f={0,core+0xd57b8,{bits,0,0},0};
    return invokeTimer(&f);
}
static int stop(VM *L){(void)L;return 0;}
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
#define SEND(bits) CHECK(send((bits))==1)
int backgroundTest(void);
static int reportIs(void *dll,unsigned code){
    C5MLCompatibilityFn report=(C5MLCompatibilityFn)GetProcAddress(dll,"C5MLCompatibility");
    return report && report()==code;
}
static int exercise(VM *L){
    int check=backgroundTest();
    if(check)return 1000+check;
    C5MLRecipient stale={0};
    core=LoadLibraryW(TEST_CORE);
    CHECK(core);
    const C5MLHookService svc={sizeof svc,C5ML_HOOK_ABI,image,0};
    void *release=LoadLibraryW(RELEASE_PATH);
    CHECK(release);
    C5MLBindHooksFn verify=(C5MLBindHooksFn)GetProcAddress(release,"C5MLBindHooks");
    CHECK(verify && !verify(&svc) && FreeLibrary(release));
    image[0]=9;
    void **slot=(void **)(image+0x561bf8);
    *slot=image+0x2a3420;
    void **frame=(void **)(image+0x531204);
    *frame=image+0xd0a20;
    for(int pass=0;pass<12;pass++){
        void *dll=LoadLibraryW(MODULE_PATH);
        CHECK(dll);
        if(!pass){
            int (*run)(void)=(int (*)(void))GetProcAddress(dll,"recoveryCases");
            CHECK(run);
            int rc=run();
            if(rc)return 2000+rc;
        }
        Function init=(Function)GetProcAddress(dll,"luaopen_Civ5NetSystemFixes");
        C5MLBindHooksFn bind=(C5MLBindHooksFn)GetProcAddress(dll,"C5MLBindHooks");
        CHECK(bind && init && !bind(0) && reportIs(dll,C5ML_COMPAT_UNKNOWN));
        CHECK(!c5mlInitVM(&rt,L,init,stop)); // no service
        const C5MLHooks *hooks=0;
        const C5MLHooksV2 *shared=0;
        if(pass%2){
            C5MLBindHooksV2Fn v2=GetProcAddress(dll,"C5MLBindHooksV2");
            C5MLHookServiceV2 service={sizeof service,C5ML_SHARED_ABI,image,0};
            CHECK(v2 && !v2(0) && !v2(&service));
            service.original=c5mlOriginal;
            shared=v2(&service);
            CHECK(shared && shared->count==2 && shared->items[0].entry==slot && shared->items[1].entry==frame);
            CHECK(shared->rules[0].phase==C5ML_FILTER && shared->rules[1].phase==C5ML_OBSERVE_AFTER);
            CHECK(shared->rules[0].group!=shared->rules[1].group);
            if(pass==1)*frame=0;
            CHECK(c5mlAttachV2(&bindings,&rt.lifetime,shared,"NetSystemFixes"));
            CHECK(bindings.count==(pass==1?1u:2u));
            if(pass==1){CHECK(!*frame);*frame=image+0xd0a20;}
        }else{
            hooks=bind(&svc);
            CHECK(hooks && hooks->items[0].entry==slot);
            CHECK(hooks->count==2 && hooks->items[1].entry==frame && hooks->items[1].shape==C5ML_AFTER_INT0);
            *frame=0;
            CHECK(!c5mlAttach(&bindings,&rt.lifetime,hooks) && *slot==image+0x2a3420);
            *frame=image+0xd0a20;
            CHECK(c5mlAttach(&bindings,&rt.lifetime,hooks));
        }
        CHECK(reportIs(dll,pass==1?C5ML_COMPAT_PARTIAL:C5ML_COMPAT_OK));
        CHECK(!send(1));
        CHECK(c5mlInitVM(&rt,L,init,stop)==2);
        CHECK(!c5mlAcquireRecipient(stale));
        if(shared){CHECK(!c5mlAttachV2(&bindings,&rt.lifetime,shared,"NetSystemFixes"));}
        else{CHECK(!c5mlAttach(&bindings,&rt.lifetime,hooks));}
        C5MLCall wrong={0};
        CHECK(!invokeTimer(&wrong));
        *indexWord=2;
        CHECK(!send(1));
        *indexWord=0;
        U *a=buffer,*b=a+0x400080/4;
        a[0]=b[0]=0;
        buffer[0x800100/4]=0;
        for(U j=1;j<=100000;j++)SEND(j);
        CHECK(a[0]==128 && a[32]==128 && a[33]==0xab && !a[34] && !a[35] && a[36]==100000);
        SEND(0);
        CHECK(a[0]==128 && !a[36]);
        a[0]=256;a[64]=128;a[65]=0x42;a[68]=23;
        SEND(11);
        CHECK(a[0]==384 && a[65]==0x42 && a[68]==23 && a[100]==11);
        buffer[0x800100/4]=1;
        SEND(22);
        CHECK(b[0]==128 && b[36]==22 && a[100]==11);
        buffer[0x800100/4]=2;
        a[0]=384; // previous generation's same tail must not be merged
        SEND(33);
        CHECK(a[0]==512 && a[100]==11 && a[132]==33);
        a[0]=0x400000-128;
        b[0]=777;
        SEND(44);
        SEND(55);
        CHECK(a[0]==0x400000 && a[0x400000/4+4]==55 && b[0]==777);
        a[0x400000/4+1]=1;
        SEND(66);
        CHECK(a[0]==0x400000 && a[0x400000/4+4]==55 && b[0]==777);
        a[0]=3;SEND(77);CHECK(a[0]==3);
        a[0]=0xffffffffu;SEND(88);CHECK(a[0]==0xffffffffu);
        stale=c5mlRecipientAt(&routes[0].topic,0);
        CHECK(c5mlAcquireRecipient(stale));
        CHECK(c5mlCloseVM(&rt,rt.current,1)==C5ML_DRAINING);
        CHECK(!send(99));
        CHECK(!c5mlDetach(&bindings));
        c5mlReleaseRecipient(stale);
        CHECK(c5mlCloseVM(&rt,rt.current,1)==C5ML_CLOSED_VM);
        CHECK(c5mlDetach(&bindings));
        CHECK(*slot==image+0x2a3420 && *frame==image+0xd0a20);
        CHECK(FreeLibrary(dll) && !GetModuleHandleW(MODULE_PATH));
        c5mlReleased(&rt);
        CHECK(!send(100));
        lua_settop(L,0);
    }
    // Both recovery paths and ordered preparation are automatic. Check each group independently.
    static void *events[14];
    for(U fail=0;fail<6;fail++){
        void *module=LoadLibraryW(MODULE_PATH);
        CHECK(module);
        const C5MLHooksV2 *(*groups)(unsigned char *,void **)=GetProcAddress(module,"fixtureGroups");
        unsigned (*active)(void)=GetProcAddress(module,"fixtureRecovery");
        CHECK(groups && active);
        for(U i=0;i<14;i++)events[i]=image+100+i;
        const C5MLHooksV2 *set=groups(image,events);
        CHECK(set && set->count==16);
        for(U i=2;i<7;i++)CHECK(set->rules[i].phase==C5ML_OBSERVE_BEFORE && set->rules[i].group==3);
        CHECK(set->rules[7].group==6 && set->rules[7].phase==C5ML_OBSERVE_BEFORE);
        for(U i=8;i<10;i++)CHECK(set->rules[i].phase==C5ML_COOPERATIVE && set->rules[i].group==4);
        CHECK(set->rules[10].phase==C5ML_OBSERVE_BEFORE && set->rules[10].group==5);
        CHECK(set->rules[11].phase==C5ML_FILTER && set->rules[11].group==5);
        for(U i=12;i<15;i++)CHECK(set->rules[i].phase==C5ML_OBSERVE_BEFORE && set->rules[i].group==6);
        CHECK(set->rules[15].phase==C5ML_REPLACE && set->rules[15].group==7 && !set->rules[15].writes);
        if(fail==1)events[4]=0;
        if(fail==2)events[7]=0;
        if(fail==3)events[9]=0;
        if(fail==4)events[13]=0;
        if(fail==5)events[5]=0;
        C5MLHook guard={C5ML_INT_PTR_PTR_WORD,events+5,events[5],banFilter};
        C5MLRule rule={C5ML_FILTER,0,6,0};
        C5MLHooksV2 other={sizeof other,C5ML_SHARED_ABI,1,&guard,0,&rule,0};
        static C5MLBindings bans;
        static C5MLRuntime guardRt=C5ML_RUNTIME_INIT;
        if(!fail)CHECK(c5mlAttachV2(&bans,&guardRt.lifetime,&other,"HostGuard"));
        CHECK(c5mlAttachV2(&bindings,&rt.lifetime,set,"NetSystemFixes"));
        if(fail==2)CHECK(c5mlAttachV2(&bans,&guardRt.lifetime,&other,"HostGuard"));
        CHECK(bindings.count==(fail==1?11u:fail==4?12u:fail==5?15u:fail?14u:16u));
        CHECK(active()==(fail==1?0u:fail==2?7u:fail==4?15u:31u));
        CHECK(reportIs(module,fail?C5ML_COMPAT_PARTIAL:C5ML_COMPAT_OK));
        if(fail==3)CHECK(events[8]==image+108 && !events[9]);
        if(fail==1){
            for(U i=0;i<4;i++)CHECK(events[i]==image+100+i);
            CHECK(!events[4]);
        }
        if(fail==2)CHECK(events[6]==image+106 && !events[7]);
        if(!fail || fail==2)CHECK(c5mlDetach(&bans));
        CHECK(c5mlDetach(&bindings) && FreeLibrary(module));
    }
    image[0]=11;
    void *dll=LoadLibraryW(MODULE_PATH);
    CHECK(dll);
    C5MLBindHooksFn bind=(C5MLBindHooksFn)GetProcAddress(dll,"C5MLBindHooks");
    const C5MLHooks *h=bind(&svc);
    CHECK(reportIs(dll,C5ML_COMPAT_OK));
    CHECK(h && h->count==1 && h->items[0].entry==(void**)(image+0x56f3a0));
    CHECK(FreeLibrary(dll));
    image[0]=8; // Only the lobby path changed. Both hooks must survive.
    dll=LoadLibraryW(MODULE_PATH);
    CHECK(dll);
    bind=(C5MLBindHooksFn)GetProcAddress(dll,"C5MLBindHooks");
    CHECK(bind);
    h=bind(&svc);
    CHECK(reportIs(dll,C5ML_COMPAT_PARTIAL));
    CHECK(h && h->count==2 && h->items[0].entry==slot && h->items[1].entry==frame);
    CHECK(FreeLibrary(dll));
    image[0]=1;
    dll=LoadLibraryW(MODULE_PATH);
    CHECK(dll);
    bind=(C5MLBindHooksFn)GetProcAddress(dll,"C5MLBindHooks");
    CHECK(bind);
    h=bind(&svc);
    CHECK(reportIs(dll,C5ML_COMPAT_PARTIAL));
    CHECK(h && h->count==1 && h->items[0].entry==frame && h->items[0].shape==C5ML_AFTER_INT0);
    CHECK(FreeLibrary(dll));
    image[0]=0;
    dll=LoadLibraryW(MODULE_PATH);
    CHECK(dll);
    bind=(C5MLBindHooksFn)GetProcAddress(dll,"C5MLBindHooks");
    CHECK(bind && !bind(&svc) && reportIs(dll,C5ML_COMPAT_NONE));
    CHECK(FreeLibrary(dll));
    CHECK(FreeLibrary(core));
    return 0;
}
__declspec(dllexport) int test(VM *L){
    int result=exercise(L);
    lua_pushinteger(L,result);
    return 1;
}
