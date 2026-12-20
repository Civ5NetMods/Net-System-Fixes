#include "Hooks.h"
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
static void updateView(Byte *state,float seconds);
#include "Background.h"
static void dispatch(U va,void *object){
    ((void (__thiscall *)(void *))address(va))(object);
}
static int coreBusy(Byte *core){
    typedef Byte (__thiscall *Busy)(void *);
    return ((Busy)field(field(core,0),0x3a4))(core)!=0;
}
static void updateView(Byte *state,float seconds){
    ((void (__thiscall *)(void *,float))address(UpdateView))(state,seconds);
}

static int timer(C5MLCall *f){
    Byte *core=GetModuleHandleW(L"CvGameCore_Expansion2.dll");
    if(!core || f->caller!=core+0xd57b8)return 0;
    U index=__atomic_load_n(queues,__ATOMIC_ACQUIRE);
    if(index>1)return 0;
    return resyncUpdate(queues+(0xc80+index*0x800180)/4,f->args[0]);
}
__declspec(dllexport) const C5MLHooks *C5MLBindHooks(const C5MLHookService *s){
    static C5MLHook hooks[2];
    static C5MLHooks set={sizeof set,C5ML_HOOK_ABI,1,hooks,0};
    static const struct {Byte digest[32];struct {U slot,method,queues;} rva;} builds[]={
        // Steam 1.0.3.279 DX9 and DX10/11, respectively.
        {{0x2B,0x94,0x44,0xC8,0x84,0x77,0x71,0x7A,0x19,0xB3,0xCE,0x91,0xDB,0x67,0x98,0x69,0xEB,0xB5,0x2D,0x15,0x29,0xF0,0x0A,0x68,0x49,0x17,0x9B,0x3E,0xA9,0x0D,0x8B,0xE0},{0x561bf8,0x2a3420,0x1483800}},
        {{0xA7,0xB4,0xF5,0x20,0x48,0xBB,0x58,0x90,0xB1,0xF3,0x16,0x85,0x2F,0x1C,0x0E,0x12,0xBB,0xD6,0xE5,0xE9,0x68,0x5D,0x20,0xB1,0x67,0xFB,0xD3,0x52,0x19,0x6B,0xD5,0x86},{0x56f3a0,0x273890,0x1493980}}
    };
    if(!s || s->size!=sizeof *s || s->abi!=C5ML_HOOK_ABI || !s->image || !s->matchesExe || queues)return 0;
    Byte *game=s->image;
    for(U i=0;i<sizeof builds/sizeof *builds;i++){
        if(!s->matchesExe(builds[i].digest))continue;
        if(i==0){
            exe=game;
            hooks[1]=(C5MLHook){C5ML_AFTER_INT0,(void **)address(FrameSlot),address(FrameMethod),afterFrame};
            set.count=2;
        }
        hooks[0]=(C5MLHook){C5ML_VOID_WORD,(void **)(game+builds[i].rva.slot),game+builds[i].rva.method,timer};
        queues=(U *)(game+builds[i].rva.queues);
        return &set;
    }
    return 0;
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
    // Older loaders cannot bind the timer. Never report a working fix there.
    if(!queues)return 0;
    lua_createtable(L,0,1);
    lua_pushcclosure(L,canToggle,0);
    lua_setfield(L,-2,"C5MLCanToggle");
    return 1;
}
