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
static U tickMs(void){return GetTickCount();}
static int lostInBackground(Byte *device){
    void *active=GetActiveWindow();
    if(!device || (active && !IsIconic(active)))return 0;
    typedef U (__stdcall *TestCooperativeLevel)(void *);
    TestCooperativeLevel test=(*(TestCooperativeLevel **)device)[3];
    // DEVICELOST only. Leave DEVICENOTRESET and reset entirely to Civ V.
    return test(device)==0x88760868u;
}
static void report(const char *event,U count){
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
}
static void dispatch(U va,void *object);
static int coreBusy(Byte *core);
static void runUpdate(U method,Byte *state,float seconds);
#include "Background.h"
static void dispatch(U va,void *object){
    ((void (__thiscall *)(void *))address(va))(object);
}
static int coreBusy(Byte *core){
    typedef Byte (__thiscall *Busy)(void *);
    return ((Busy)field(field(core,0),0x3a4))(core)!=0;
}
static void runUpdate(U method,Byte *state,float seconds){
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
static int assessed,timerEnabled,frameEnabled,expectsFrame;
__declspec(dllexport) unsigned __cdecl C5MLCompatibility(void){
    if(!assessed)return C5ML_COMPAT_UNKNOWN;
    int resync=timerEnabled;
    int missingBackground=(expectsFrame && !frameEnabled) || (frameEnabled && !lobby.Menu);
    if(resync){
        Byte *core=GetModuleHandleW(L"CvGameCore_Expansion2.dll");
        if(core)resync=resolveCaller(core)!=0;
        else if(missingBackground)return C5ML_COMPAT_PARTIAL;
        else return C5ML_COMPAT_UNKNOWN;
    }
    if(!resync && !frameEnabled)return C5ML_COMPAT_NONE;
    if(!resync || missingBackground)return C5ML_COMPAT_PARTIAL;
    return C5ML_COMPAT_OK;
}
__declspec(dllexport) const C5MLHooks *C5MLBindHooks(const C5MLHookService *s){
    static C5MLHook hooks[2];
    static C5MLHooks set={sizeof set,C5ML_HOOK_ABI,0,hooks,0};
    if(!s || s->size!=sizeof *s || s->abi!=C5ML_HOOK_ABI || !s->image || queues)return 0;
    Byte *game=s->image;
    CivImage image;
    if(!ciLoaded(&image,game))return 0;
    TimerLayout t;
    int resync=timerLayout(&image,&t);
    int background=frameLayout(&image,&layout);
    Byte *core=GetModuleHandleW(L"CvGameCore_Expansion2.dll");
    if(resync && core && !resolveCaller(core))resync=0;
    assessed=1;
    // The minimized-window workaround is only needed by the DX9 executable.
    expectsFrame=game==GetModuleHandleW(L"CivilizationV.exe");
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
    if(!set.count)return 0;
    queues=(U *)(game+(resync?t.queues:layout.queues));
    if(game==GetModuleHandleW(0)){
        report("compatible paths (1 resync, 2 background)",resync+2*background);
        if(background)report("dx9 lobby background available",lobby.Menu!=0);
    }
    return &set;
}

typedef struct lua_State VM;
__declspec(dllimport) void lua_createtable(VM *,int,int);
__declspec(dllimport) void lua_pushinteger(VM *,int);
__declspec(dllimport) void lua_pushcclosure(VM *,int (*)(VM *),int);
__declspec(dllimport) void lua_setfield(VM *,int,const char *);

static int canToggle(VM *L){
    lua_pushinteger(L,1);
    return 1;
}
__declspec(dllexport) int luaopen_Civ5NetSystemFixes(VM *L){
    // The loader must have bound at least one supported feature.
    if(!queues)return 0;
    lua_createtable(L,0,1);
    lua_pushcclosure(L,canToggle,0);
    lua_setfield(L,-2,"C5MLCanToggle");
    return 1;
}
