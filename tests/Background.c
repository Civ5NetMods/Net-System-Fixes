// Exercise the real frame policy and records with isolated synthetic memory.
#include "Hooks.h"
#include "../src/Resync.h"
typedef unsigned U;
typedef unsigned char Byte;
static U now,steps,checks,trace,logged;
static int lost,busy,disconnect;
static Byte memory[0x5800000],app[0x1500],view[0x200],net[16],menu[8],ui[8];
static Byte clockObject[0x58];
static U loadingHost,proxyCalls;
static U *queues;
static U tickMs(void){return now;}
static int lostInBackground(Byte *device){++checks;return device && lost;}
static void report(const char *event,U n){(void)event;logged=n;}
static int coreBusy(Byte *core){return core && busy;}
static void dispatch(U va,void *object);
static void runUpdate(U method,Byte *state,float delta);
#include "../src/Background.h"
static C5MLCall call={app,0,{0},1};
static int hostLoading(const BackgroundView *v,U at){
    return loadingHost && at==now && v->session==net;
}
static int loadingTargets(Byte *clock,Byte *proxy){
    return clock==clockObject && proxy==net;
}
static void runProxy(Byte *proxy,float delta){
    if(proxy!=net || delta!=0.03125f)trace=0;
    ++proxyCalls;
    afterFrame(&call);
}
static void dispatch(U va,void *object){
    if(va==loading.tick && object==clockObject){
        double delta=0.03125;
        __builtin_memcpy(clockObject+16,&delta,sizeof delta);
        trace=trace*10+7;
        return;
    }
    U code=va==layout.Prepare && object==app?1:va==layout.DrainFirst && object==address(layout.FirstQueue)?2:
        va==layout.DrainCore && object==address(layout.CoreQueue)?3:va==layout.DrainView && object==address(layout.ViewQueue)?4:
        va==layout.DrainEvents && object==queues?5:9;
    trace=trace*10+code;
    if(code==5 && disconnect==1)*(Byte **)(app+0x6f0)=0;
    if(code==5 && disconnect==6)*(Byte **)net=view;
    if(code==5 && disconnect==7)loadingHost=0;
}
static void runUpdate(U method,Byte *state,float delta){
    U code=method==layout.UpdateView && state==view?6:
        method==lobby.UpdateMenu && state==menu?7:method==lobby.UpdateUI && state==ui?8:9;
    trace=trace*10+(delta>0.049f?code:9);
    if(code==7){
        if(disconnect==2)*(Byte **)net=0;
        if(disconnect==3)*(Byte **)(app+0x6f4)=view;
        if(disconnect==4)*(Byte **)address(lobby.UI)=view;
        if(disconnect==5)*(Byte **)net=view;
    }
    ++steps;
    afterFrame(&call); // Reentry is ignored.
}
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
static void tick(U ms){now+=ms;trace=0;afterFrame(&call);}
int backgroundTest(void){
    exe=memory;
    layout.FrameSlot=0x531204;
    layout.FrameMethod=0xd0a20;
    layout.App=0x739238;
    layout.Device=0x286d2a0;
    layout.GameView=0x541518;
    layout.Network=0x2861084;
    layout.NetProxy=0x5783504;
    layout.Clock=0x578350c;
    layout.LastFrame=0x73a2e0;
    layout.TimeLow=0x73a2d8;
    layout.TimeHigh=0x73a2dc;
    layout.PublicLow=0x2485320;
    layout.PublicHigh=0x2485324;
    layout.Playback=0x2485330;
    layout.Prepare=0xc9c60;
    layout.FirstQueue=0x2485380;
    layout.DrainFirst=0xcde50;
    layout.CoreQueue=0x2485600;
    layout.DrainCore=0xced50;
    layout.ViewQueue=0x2484880;
    layout.DrainView=0xcda10;
    layout.DrainEvents=0xc7710;
    layout.UpdateView=0x100380;
    queues=wordAt(0x1483800);
    *(Byte **)address(layout.App)=app;
    *(Byte **)address(layout.Network)=net;
    *(Byte **)address(layout.NetProxy)=net;
    *(Byte **)address(layout.Clock)=net;
    *(Byte **)address(layout.Device)=net;
    *(Byte **)net=net;
    *(Byte **)(net+8)=net;
    *(Byte **)(app+0x6f0)=view;
    *(Byte **)(app+0x1460)=net;
    *(Byte **)view=address(layout.GameView);
    view[0x1c0]=1;
    U *q=queues+0xc80/4;
    CHECK(resyncUpdate(q,3));
    *wordAt(layout.TimeLow)=0xffffffffu;
    tick(0);
    tick(50);
    CHECK(!steps && checks==1);
    lost=1;
    *wordAt(layout.LastFrame)=100; // stock frame ran
    tick(50);
    CHECK(!steps && checks==1);
    tick(49);
    CHECK(!steps);
    tick(1);
    CHECK(steps==1 && logged==1 && trace==123456);
    CHECK(*wordAt(layout.PublicLow)==49 && *wordAt(layout.TimeHigh)==1 && *wordAt(layout.PublicHigh)==1);
    CHECK(q[0]==256 && q[33]==NSP_TIMER && q[65]==2 && q[68]==150);
    busy=1;tick(50);
    CHECK(steps==2 && trace==12456);
    lost=0;tick(50);
    CHECK(!trace && logged==2);
    lost=1;busy=0;
    *(Byte **)net=0;tick(50);CHECK(!trace);
    *(Byte **)net=net;
    view[0x1c0]=0;tick(50);CHECK(!trace);
    view[0x1c0]=1;
    *(Byte **)(app+0x6f4)=net;tick(50);CHECK(!trace);
    *(Byte **)(app+0x6f4)=0;
    q[0]=7;tick(50);CHECK(!trace);
    q[0]=NSP_CAPACITY;tick(50);CHECK(trace==123456 && q[0]==NSP_CAPACITY);
    disconnect=1;tick(50);
    CHECK(trace==12345 && steps==3);
    *(Byte **)(app+0x6f0)=view;
    disconnect=0;call.result=0;tick(50);CHECK(!trace);
    call.result=1;
    now=0xfffffff0;
    *wordAt(layout.LastFrame)=now;
    tick(0);
    tick(50);CHECK(steps==4 && *wordAt(layout.LastFrame)==34);
    for(U i=0;i<6000;i++)tick(1);
    CHECK(steps==124);
    // Enter an empty lobby, with no loaded match and no GameView fields.
    lost=0;tick(50);
    lobby=(LobbyLayout){0x541f1c,0x104880,0x28491dc,0x2b09f0};
    *(Byte **)menu=address(lobby.Menu);
    *(Byte **)(app+0x6f0)=menu;
    *(Byte **)(app+0x1460)=0;
    *(Byte **)(net+8)=0;
    q[0]=0;
    lost=1;tick(50);CHECK(!trace); // no UI
    *(Byte **)address(lobby.UI)=ui;
    *(Byte **)net=0;tick(50);CHECK(!trace); // offline menu
    *(Byte **)net=net;
    *(Byte **)menu=view;tick(50);CHECK(!trace); // other front-end state
    *(Byte **)menu=address(lobby.Menu);
    tick(50);CHECK(trace==124578 && logged==1 && q[0]==128 && q[33]==2);
    tick(49);CHECK(!trace);
    tick(1);CHECK(trace==124578 && q[0]==256);
    *(Byte **)(app+0x1460)=net;
    *(Byte **)(net+8)=net;
    tick(50);CHECK(trace==1234578);
    busy=1;tick(50);CHECK(trace==124578);
    busy=0;
    *wordAt(layout.LastFrame)=now+50;
    tick(50);CHECK(!trace); // no duplicate when stock frame advances
    disconnect=1;tick(50);CHECK(trace==12345);
    *(Byte **)(app+0x6f0)=menu;
    for(disconnect=2;disconnect<=5;disconnect++){
        tick(50);CHECK(trace==123457);
        *(Byte **)net=net;
        *(Byte **)(app+0x6f4)=0;
        *(Byte **)address(lobby.UI)=ui;
    }
    disconnect=0;
    lost=0;tick(50);CHECK(!trace);
    lost=1;lobby.Menu=0;tick(50);CHECK(!trace);
    *(Byte **)(app+0x6f0)=view;tick(50);CHECK(trace==123456);

    // Same stalled-frame cadence as the minimized host on turn 96.
    // The proxy must run exactly once, with the clock delta, never UpdateView.
    loading.tick=0x4d4210;
    *(Byte **)address(layout.Clock)=clockObject;
    U before=steps;
    view[0x1c0]=0;
    tick(63);CHECK(!trace && !proxyCalls);
    loadingHost=1;
    for(U i=0;i<1094;i++){
        q[0]=0;tick(62+(i&1));
        CHECK(trace==123457 && proxyCalls==i+1 && q[0]==128 && steps==before);
    }
    tick(49);CHECK(!trace && proxyCalls==1094);
    tick(1);CHECK(trace==123457 && proxyCalls==1095);
    view[0x1c0]=1;
    *(Byte **)(net+8)=0;tick(50);CHECK(trace==123457 && proxyCalls==1096);
    *(Byte **)(net+8)=net;
    *(Byte **)(app+0x6f4)=menu;tick(50);CHECK(trace==123457 && proxyCalls==1097);
    busy=1;tick(50);CHECK(trace==12457 && proxyCalls==1097);
    busy=0;disconnect=6;tick(50);CHECK(trace==12345 && proxyCalls==1097);
    *(Byte **)net=net;
    disconnect=7;tick(50);CHECK(trace==12345 && proxyCalls==1097);
    disconnect=0;tick(50);CHECK(!trace && proxyCalls==1097);
    loadingHost=1;lost=0;tick(50);CHECK(!trace && proxyCalls==1097);
    lost=1;*wordAt(layout.LastFrame)=now+50;tick(50);CHECK(!trace && proxyCalls==1097);
    *(Byte **)(app+0x6f4)=0;tick(50);CHECK(trace==123456 && steps==before+1 && proxyCalls==1097);
    return 0;
}
