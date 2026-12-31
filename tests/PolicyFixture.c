// Synthetic SDK for lifetime and queue-policy tests. Real discovery is
// exercised separately by Profiles.cjs against data-only game images.
#include "../src/FixLayout.h"
static int fixtureImage(CivImage *im,const void *base){
    im->bytes=base;return base!=0;
}
static int fixtureTimer(const CivImage *im,TimerLayout *t){
    int dx9=im->bytes[0]==9 || im->bytes[0]==8;
    *t=(TimerLayout){dx9?0x561bf8:0x56f3a0,dx9?0x2a3420:0x273890,dx9?0x1483800:0x1493980};
    return dx9 || im->bytes[0]==11;
}
static int fixtureFrame(const CivImage *im,FrameLayout *f){
    f->FrameSlot=0x531204;f->FrameMethod=0xd0a20;f->queues=0x1483800;
    return im->bytes[0]==9 || im->bytes[0]==8 || im->bytes[0]==1;
}
static int fixtureLobby(const CivImage *im,const FrameLayout *f,LobbyLayout *l){
    if(!f->FrameSlot || im->bytes[0]!=9)return 0;
    l->Menu=0x541f1c;
    return 1;
}
static unsigned fixtureCaller(const CivImage *im){return im->bytes?0xd57b8:0;}
#define ciLoaded fixtureImage
#define timerLayout fixtureTimer
#define timerCaller fixtureCaller
#define frameLayout fixtureFrame
#define lobbyLayout fixtureLobby
static unsigned clockValue;
#define NSF_TEST_CLOCK clockValue
static unsigned logCount,logTurn;
static const char *lastLog;
static void captureLog(const char *event,unsigned turn){
    ++logCount;lastLog=event;logTurn=turn;
}
static int logged(unsigned count,unsigned turn,const char *expected){
    if(logCount!=count || logTurn!=turn || !lastLog)return 0;
    const char *p=lastLog;
    while(*p && *p==*expected){++p;++expected;}
    return *p==*expected;
}
#define NSF_TEST_REPORT captureLog
#include "../src/Module.c"
#include "RecoveryCases.h"

// The live EXE guard stays intact. Inject only synthetic slots into the rule builder.
__declspec(dllexport) const C5MLHooksV2 *fixtureGroups(Byte *game,void **slots){
    static C5MLHook items[C5ML_SHARED_LIMIT];
    static const C5MLHooks set={sizeof set,C5ML_HOOK_ABI,C5ML_SHARED_LIMIT,items,0};
    const C5MLHooks *base=describeHooks(game,0);
    if(!base || base->count!=2)return 0;
    items[0]=base->items[0];items[1]=base->items[1];
    C5MLHandler handlers[]={recLoad,recOptions,recReady,recBarrier,recDone,recFrame,orderSignal,orderFrame};
    for(U i=0;i<RecHooks+2;i++)
        items[2+i]=(C5MLHook){C5ML_VOID_WORD,slots+i,slots[i],handlers[i]};
    items[10]=(C5MLHook){C5ML_VOID_WORD,slots+8,slots[8],flushPoll};
    items[11]=(C5MLHook){C5ML_VOID_PTR_WORD_WORD,slots+9,slots[9],flushLocal};
    for(U i=10;i<13;i++)items[i+2]=(C5MLHook){C5ML_VOID_WORD,slots+i,slots[i],turnMessage};
    items[15]=(C5MLHook){C5ML_VOID_PTR_WORD,slots+13,slots[13],turnBroadcast};
    liveBinding=recEnabled=wakeEnabled=rngEnabled=1;
    loading.tick=0x4d4210;
    joinPath.slot=RVA(slots+5);joinPath.method=RVA(slots[5]);
    U count=set.count;
    addJoinHook(items,&count);
    if(count!=set.count)return 0;
    return shareHooks(&set);
}
__declspec(dllexport) unsigned fixtureRecovery(void){
    return recEnabled | (wakeEnabled<<1) | (rngEnabled<<2) | (orderEnabled<<3) | (turnEnabled<<4);
}
