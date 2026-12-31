#include "Hooks.h"
#include "C5MLCompatibility.h"
#include "Resync.h"

typedef unsigned char Byte;
typedef unsigned U;
__declspec(dllimport) Byte *__stdcall GetModuleHandleW(const unsigned short *);
static U *queues;

typedef unsigned short W;
#define WIN __declspec(dllimport)
WIN U __stdcall GetTickCount(void);
WIN void *__stdcall GetActiveWindow(void);
WIN int __stdcall IsIconic(void *);
WIN int __stdcall SHGetFolderPathW(void *,int,void *,U,W *);
WIN void *__stdcall CreateFileW(const W *,U,U,void *,U,U,void *);
WIN int __stdcall WriteFile(void *,const void *,U,U *,void *);
WIN int __stdcall CloseHandle(void *);
int _fltused=0;
#ifndef NSF_TEST_CLOCK
static U tickMs(void){return GetTickCount();}
#else
static U tickMs(void){return NSF_TEST_CLOCK;}
#endif
static int lostInBackground(Byte *device){
    void *active=GetActiveWindow();
    if(!device || (active && !IsIconic(active)))return 0;
    typedef U (__stdcall *TestCooperativeLevel)(void *);
    TestCooperativeLevel test=(*(TestCooperativeLevel **)device)[3];
    // DEVICELOST only. Leave DEVICENOTRESET and reset entirely to Civ V.
    return test(device)==0x88760868u;
}
static void report(const char *event,U count){
#ifdef NSF_TEST_REPORT
    NSF_TEST_REPORT(event,count);
#elif defined(NSF_TEST_CLOCK)
    (void)event;(void)count;
#else
    W path[360];
    static const W suffix[]=L"\\My Games\\Sid Meier's Civilization 5\\Logs\\NetSystemFixes.log";
    if(SHGetFolderPathW(0,5,0,0,path))return;
    U n=0;
    while(n<260 && path[n])++n;
    if(n>=260)return;
    for(U i=0;i<sizeof suffix/sizeof *suffix;i++)path[n+i]=suffix[i];
    void *file=CreateFileW(path,4,3,0,4,0x80,0); // FILE_APPEND_DATA, OPEN_ALWAYS
    if(file==(void*)-1)return;
    char line[96],digits[10];
    n=0;
    for(U field=0;field<2;field++){
        U value=field?count:tickMs(),len=0;
        do{digits[len++]=(char)('0'+value%10);value/=10;}while(value);
        while(len)line[n++]=digits[--len];
        if(!field){
            line[n++]=' ';
            while(*event && n<76)line[n++]=*event++;
            line[n++]=' ';
        }
    }
    line[n++]='\r';line[n++]='\n';
    U written;
    WriteFile(file,line,n,&written,0);
    CloseHandle(file);
#endif
}
static void dispatch(U va,void *object);
static int coreBusy(Byte *core);
static void runUpdate(U method,Byte *state,float seconds);
#include "Background.h"
#include "HostRecovery.h"
static int hostLoading(const BackgroundView *v,U now){
    if(!recEnabled || !loading.tick || GetCurrentThreadId()!=recThread ||
       !watch.active || watch.seen[watch.host] || now-watch.started>600000 ||
       (U)v->session!=recSession || wakeBusy || pollDepth)return 0;
    U host,n;
    return recHost(&host,&n)==(U *)v->session && host==watch.host && n==watch.n;
}
static int loadingTargets(Byte *clock,Byte *proxy){
    if(!recMemory(clock,0x44) || field(clock,0)!=address(loading.clockTable) ||
       pointerAt(loading.clockTable+8)!=address(loading.tick) ||
       !recMemory(proxy,4) || field(proxy,0)!=address(orderPath.frameSlot-0x74) ||
       !wakeMethodValid(orderPath.frameSlot,orderPath.frame))return 0;
    return 1;
}
static void runProxy(Byte *proxy,float delta){
    typedef void (__thiscall *Update)(void *,float);
    ((Update)pointerAt(orderPath.frameSlot))(proxy,delta);
}
static void dispatch(U va,void *object){
    ((void (__thiscall *)(void *))address(va))(object);
}
static int coreBusy(Byte *core){
    typedef Byte (__thiscall *Busy)(void *);
    return ((Busy)field(field(core,0),0x3a4))(core)!=0;
}
static void runUpdate(U method,Byte *state,float seconds){
    // The minimized DX9 path calls UpdateView directly, bypassing the slot.
    if(recEnabled && method==rec.methods[RecFrame] && (watch.active || retry.session)){
        C5MLCall frame={state,0,{0},0};
        recFrame(&frame);
    }
    ((void (__thiscall *)(void *,float))address(method))(state,seconds);
}

// The core may be loaded after the main menu. Resolve its caller once per
// image, only on the resync path. A foreign caller always gets stock behavior.
static Byte *checkedCore;
static unsigned coreReturn;
static unsigned resolveCaller(Byte *core){
    if(!core)return 0;
    if(__atomic_load_n(&checkedCore,__ATOMIC_ACQUIRE)==core)
        return __atomic_load_n(&coreReturn,__ATOMIC_ACQUIRE);
    CivImage image;
    unsigned result=ciLoaded(&image,core)?timerCaller(&image):0;
    __atomic_store_n(&coreReturn,result,__ATOMIC_RELEASE);
    __atomic_store_n(&checkedCore,core,__ATOMIC_RELEASE);
    return result;
}
static int timer(C5MLCall *f){
    Byte *core=GetModuleHandleW(L"CvGameCore_Expansion2.dll");
    unsigned caller=resolveCaller(core);
    if(!caller || f->caller!=core+caller)return 0;
    U index=__atomic_load_n(queues,__ATOMIC_ACQUIRE);
    if(index>1)return 0;
    return resyncUpdate(queues+(0xc80+index*0x800180)/4,f->args[0]);
}
static int assessed,timerEnabled,frameEnabled,expectsFrame,liveBinding,flushEnabled;
// In the full DX9 configuration the shared ABI has no spare slot. Drive
// recovery from the existing frame callback on a stable game view. The
// device-lost path already calls recFrame in runUpdate.
static int gameFrame(C5MLCall *f){
    if(GetCurrentThreadId()==recThread && recEnabled && (watch.active || retry.session) &&
       !bg.inside && f->result && pointerAt(layout.App)==f->self &&
       recMemory(f->self,0x6f8)){
        Byte *app=f->self,*state=field(app,0x6f0);
        if(!field(app,0x6f4) && recMemory(state,4) && field(state,0)==address(layout.GameView)){
            C5MLCall frame={state,0,{0},0};
            recFrame(&frame);
        }
    }
    return afterFrame(f);
}
static void addJoinHook(C5MLHook *hooks,U *count){
    if(*count==C5ML_SHARED_LIMIT){
        U frame=*count,view=*count;
        for(U i=0;i<*count;i++){
            if(hooks[i].handle==afterFrame)frame=i;
            if(hooks[i].handle==recFrame)view=i;
        }
        if(frame==*count || view==*count)return;
        hooks[frame].handle=gameFrame;
        --(*count);
        hooks[view]=hooks[*count];
    }
    hooks[(*count)++]=(C5MLHook){C5ML_INT_PTR_PTR_WORD,(void **)address(joinPath.slot),
                                 address(joinPath.method),joinAttempt};
}
__declspec(dllexport) unsigned __cdecl C5MLCompatibility(void){
    if(!assessed)return C5ML_COMPAT_UNKNOWN;
    int resync=timerEnabled;
    int missingBackground=(expectsFrame && !frameEnabled) ||
        (frameEnabled && (!lobby.Menu || (liveBinding && !loading.tick)));
    int partial=missingBackground || (liveBinding &&
        (!recEnabled || !wakeEnabled || !rngEnabled || !orderEnabled || !flushEnabled || !turnEnabled || !joinEnabled));
    if(resync){
        Byte *core=GetModuleHandleW(L"CvGameCore_Expansion2.dll");
        if(core)resync=resolveCaller(core)!=0;
        else if(partial)return C5ML_COMPAT_PARTIAL;
        else return C5ML_COMPAT_UNKNOWN;
    }
    if(!resync && !frameEnabled && !recEnabled)return C5ML_COMPAT_NONE;
    if(!resync || partial)return C5ML_COMPAT_PARTIAL;
    return C5ML_COMPAT_OK;
}
static const C5MLHooks *describeHooks(Byte *game,U (*lookup)(U,U)){
    static C5MLHook hooks[C5ML_SHARED_LIMIT];
    static C5MLHooks set={sizeof set,C5ML_HOOK_ABI,0,hooks,0};
    if(!game || set.count)return 0;
    CivImage image;
    if(!ciLoaded(&image,game))return 0;
    image.original=lookup;
    TimerLayout t;
    int resync=timerLayout(&image,&t);
    int background=frameLayout(&image,&layout);
    Byte *core=GetModuleHandleW(L"CvGameCore_Expansion2.dll");
    if(resync && core && !resolveCaller(core))resync=0;
    assessed=1;
    // The minimized-window workaround is only needed by the DX9 executable.
    expectsFrame=background || game==GetModuleHandleW(L"CivilizationV.exe");
    if(resync && background && t.queues!=layout.queues)return 0;
    timerEnabled=resync;frameEnabled=background;
    if(resync){
        hooks[set.count++]=(C5MLHook){C5ML_VOID_WORD,(void **)(game+t.slot),game+t.method,timer};
    }
    if(background){
        if(!lobbyLayout(&image,&layout,&lobby))lobby.Menu=0;
        exe=game;
        hooks[set.count++]=(C5MLHook){C5ML_AFTER_INT0,(void **)address(layout.FrameSlot),address(layout.FrameMethod),afterFrame};
    }
    // Register recovery automatically. Only a host receiving its own full resync can arm it.
    liveBinding=game==GetModuleHandleW(0);
    if(liveBinding && recoveryLayout(&image,&rec) &&
       (!background || (layout.App==rec.app && layout.Network==rec.manager &&
                         layout.UpdateView==rec.methods[RecFrame]))){
        static const C5MLHandler handlers[]={recLoad,recOptions,recReady,recBarrier,recDone,recFrame};
        exe=game;recEnabled=1;recThread=GetCurrentThreadId();
        wakeEnabled=wakeLayout(&image,&rec,&wakePath) && wakeDispatchValid(&wakePath) &&
                    recMemory(address(wakePath.context),4);
        rngEnabled=wakeEnabled && rngLayout(&image,&rec,&wakePath,&rngPath) &&
                   recMemory(address(rngPath.players),64*24) && rngDispatchValid();
        for(U i=0;i<RecHooks;i++)
            hooks[set.count++]=(C5MLHook){C5ML_VOID_WORD,(void **)address(rec.slots[i]),
                                          address(rec.methods[i]),handlers[i]};
        // V1 has eight exclusive slots. Keep its ordinary wake intact.
        int network=lookup && (background || rngEnabled) && orderLayout(&image,&rec,&orderPath);
        if(background && network)loadingLayout(&image,&layout,orderPath.frameSlot,&loading);
        if(network && rngEnabled){
            hooks[set.count++]=(C5MLHook){C5ML_VOID_WORD,(void **)address(orderPath.table+16),
                                          address(orderPath.slice),orderSignal};
            hooks[set.count++]=(C5MLHook){C5ML_VOID_WORD,(void **)address(orderPath.frameSlot),
                                          address(orderPath.frame),orderFrame};
            if(turnLayout(&image,&rec,&turnPath)){
                for(U k=0;k<TurnKinds;k++)
                    hooks[set.count++]=(C5MLHook){C5ML_VOID_WORD,(void **)address(turnPath.table[k]+16),
                                                  address(turnPath.handler[k]),turnMessage};
                hooks[set.count++]=(C5MLHook){C5ML_VOID_PTR_WORD,(void **)address(rec.session+0x4c),
                                              address(rngPath.broadcast),turnBroadcast};
            }
        }
        if(lookup && flushLayout(&image,&rec,&flushPath)){
            hooks[set.count++]=(C5MLHook){C5ML_VOID_WORD,(void **)address(rec.session+0x54),
                                          address(flushPath.update),flushPoll};
            hooks[set.count++]=(C5MLHook){C5ML_VOID_PTR_WORD_WORD,(void **)address(rec.session+0x40),
                                          address(flushPath.direct),flushLocal};
        }
        if(lookup && joinLayout(&image,&joinPath))addJoinHook(hooks,&set.count);
    }
    if(!set.count)return 0;
    if(resync || background)queues=(U *)(game+(resync?t.queues:layout.queues));
    return &set;
}
static void reportBinding(void){
    if(!liveBinding)return;
    report("compatible paths (1 resync, 2 background)",timerEnabled+2*frameEnabled);
    if(frameEnabled)report("dx9 lobby background available",lobby.Menu!=0);
}
__declspec(dllexport) const C5MLHooks *C5MLBindHooks(const C5MLHookService *s){
    if(!s || s->size!=sizeof *s || s->abi!=C5ML_HOOK_ABI)return 0;
    const C5MLHooks *set=describeHooks(s->image,0);
    if(set)reportBinding();
    return set;
}
enum { TimerGroup=1, FrameGroup, RecoveryGroup, OrderGroup, FlushGroup, TurnGroup, JoinGroup };
__declspec(dllexport) const char *C5MLGroupName(unsigned group,int ru){
    switch(group){
    case TimerGroup:return ru?"Обновление таймера":"Timer updates";
    case FrameGroup:return ru?"Работа в фоне (DX9)":"Background updates (DX9)";
    case RecoveryGroup:return ru?"Восстановление при ресинке":"Resync recovery";
    case OrderGroup:return ru?"Подготовка сетевых шагов":"Network step preparation";
    case FlushGroup:return ru?"Ожидание ответов при ресинке":"Resync reply wait";
    case TurnGroup:return ru?"Повтор готовности в конце хода":"End-turn readiness retry";
    case JoinGroup:return ru?"Защита от входа при ресинке":"Joins during resync";
    default:return 0;
    }
}
static void boundGroups(unsigned groups){
    if(!(groups&(1u<<TimerGroup)))timerEnabled=0;
    if(!(groups&(1u<<FrameGroup)))frameEnabled=0;
    if(!(groups&(1u<<RecoveryGroup)))recEnabled=wakeEnabled=rngEnabled=0;
    orderEnabled=recEnabled && rngEnabled && (groups&(1u<<OrderGroup));
    flushEnabled=recEnabled && (groups&(1u<<FlushGroup));
    turnEnabled=orderEnabled && (groups&(1u<<TurnGroup));
    joinEnabled=recEnabled && (groups&(1u<<JoinGroup));
    if(!timerEnabled && !frameEnabled)queues=0;
    reportBinding();
}
static const C5MLHooksV2 *shareHooks(const C5MLHooks *set){
    static C5MLRule rules[C5ML_SHARED_LIMIT];
    static C5MLHooksV2 shared={sizeof shared,C5ML_SHARED_ABI,0,0,0,rules,boundGroups};
    if(!set)return 0;
    shared.items=set->items;shared.count=set->count;
    // Recovery requires the complete event sequence, independently of DX9 and the timer.
    for(U i=0;i<set->count;i++){
        C5MLHandler h=set->items[i].handle;
        if(h==timer)rules[i]=(C5MLRule){C5ML_FILTER,0,0,TimerGroup};
        else if(h==afterFrame || h==gameFrame)rules[i]=(C5MLRule){C5ML_OBSERVE_AFTER,0,0,FrameGroup};
        else if(h==joinAttempt)rules[i]=(C5MLRule){C5ML_REPLACE,0,0,JoinGroup};
        else if(h==flushPoll)rules[i]=(C5MLRule){C5ML_OBSERVE_BEFORE,0,0,FlushGroup};
        else if(h==flushLocal)rules[i]=(C5MLRule){C5ML_FILTER,0,0,FlushGroup};
        else if(h==turnMessage || h==turnBroadcast)rules[i]=(C5MLRule){C5ML_OBSERVE_BEFORE,0,0,TurnGroup};
        else if(h==orderSignal || h==orderFrame)rules[i]=(C5MLRule){C5ML_COOPERATIVE,0,0,OrderGroup};
        else rules[i]=(C5MLRule){C5ML_OBSERVE_BEFORE,0,0,RecoveryGroup};
    }
    return &shared;
}
__declspec(dllexport) const C5MLHooksV2 *C5MLBindHooksV2(const C5MLHookServiceV2 *s){
    if(!s || s->size!=sizeof *s || s->abi!=C5ML_SHARED_ABI || !s->original)return 0;
    return shareHooks(describeHooks(s->image,s->original));
}

typedef struct lua_State VM;
__declspec(dllimport) void lua_createtable(VM *,int,int);
__declspec(dllimport) void lua_pushinteger(VM *,int);
__declspec(dllimport) void lua_pushcclosure(VM *,int (*)(VM *),int);
__declspec(dllimport) void lua_setfield(VM *,int,const char *);

static int canToggle(VM *L){
    lua_pushinteger(L,recoveryCanToggle());
    return 1;
}
__declspec(dllexport) int luaopen_Civ5NetSystemFixes(VM *L){
    // The loader must have bound at least one supported feature.
    if(!queues && !recEnabled)return 0;
    lua_createtable(L,0,1);
    lua_pushcclosure(L,canToggle,0);
    lua_setfield(L,-2,"C5MLCanToggle");
    return 1;
}
