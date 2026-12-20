// Exercise the real frame policy and records with isolated synthetic memory.
#include "Hooks.h"
#include "../src/Resync.h"
typedef unsigned U;
typedef unsigned char Byte;
static U now,steps,checks,trace,logged;
static int lost,busy,disconnect;
static Byte memory[0x5800000],app[0x1500],view[0x200],net[16];
static U *queues;
static U tickMs(void){return now;}
static int lostInBackground(Byte *device){++checks;return device && lost;}
static void report(const char *event,U n){(void)event;logged=n;}
static int coreBusy(Byte *core){return core && busy;}
static void dispatch(U va,void *object);
static void updateView(Byte *state,float delta);
#include "../src/Background.h"
static C5MLCall call={app,0,{0},1};
static void dispatch(U va,void *object){
    U code=va==Prepare && object==app?1:va==DrainFirst && object==address(FirstQueue)?2:
        va==DrainCore && object==address(CoreQueue)?3:va==DrainView && object==address(ViewQueue)?4:
        va==DrainEvents && object==queues?5:9;
    trace=trace*10+code;
    if(code==5 && disconnect)*(Byte **)(app+0x6f0)=0;
}
static void updateView(Byte *state,float delta){
    trace=trace*10+(state==view && delta>0.049f?6:9);
    ++steps;
    afterFrame(&call); // Reentry is ignored.
}
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
static void tick(U ms){now+=ms;trace=0;afterFrame(&call);}
int backgroundTest(void){
    exe=memory;
    queues=wordAt(0x1883800);
    *(Byte **)address(App)=app;
    *(Byte **)address(Network)=net;
    *(Byte **)address(NetProxy)=net;
    *(Byte **)address(Clock)=net;
    *(Byte **)address(Device)=net;
    *(Byte **)net=net;
    *(Byte **)(net+8)=net;
    *(Byte **)(app+0x6f0)=view;
    *(Byte **)(app+0x1460)=net;
    *(Byte **)view=address(GameView);
    view[0x1c0]=1;
    U *q=queues+0xc80/4;
    CHECK(resyncUpdate(q,3));
    *wordAt(TimeLow)=0xffffffffu;
    tick(0);
    tick(50);
    CHECK(!steps && checks==1);
    lost=1;
    *wordAt(LastFrame)=100; // stock frame ran
    tick(50);
    CHECK(!steps && checks==1);
    tick(49);
    CHECK(!steps);
    tick(1);
    CHECK(steps==1 && logged==1 && trace==123456);
    CHECK(*wordAt(PublicLow)==49 && *wordAt(TimeHigh)==1 && *wordAt(PublicHigh)==1);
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
    *wordAt(LastFrame)=now;
    tick(0);
    tick(50);CHECK(steps==4 && *wordAt(LastFrame)==34);
    for(U i=0;i<6000;i++)tick(1);
    CHECK(steps==124);
    return 0;
}
