// Drive the real hooks with an isolated room and a clock crossing UINT_MAX.
#define EXPECT(q) do{if(!(q))return __LINE__;}while(0)
static U world[1400],net[80],room[36],roster[10],peer[6][6],signals[11];
static U appPtr,netPtr,lockTurn,fileBytes[32],flushCount,wrong;
static U *__thiscall findConnection(U *p,U i){return p==room && i<6 && peer[i][4]?peer[i]:0;}
#define RVA(p) ((U)(p)-(U)exe)
static C5MLCall view;
static void message(C5MLHandler handler,U id,U option){
    U m[20]={0};m[7]=m[12]=id;m[13]=option;
    C5MLCall f={m,0,{(U)room},0};
    if(handler(&f))wrong++;
}
static void load(U turn){
    U m[20]={0};
    clockValue=~0u-1000;
    lockTurn=turn;
    signals[0]=signals[1]=signals[6]=0;signals[10]=roster[9];
    ((Byte *)signals)[22]=1;
    m[0]=(U)world;m[4]=0x79;m[7]=roster[1];
    m[17]=(U)fileBytes;m[18]=m[19]=(U)(fileBytes+32);
    C5MLCall f={m,0,{(U)room},0};
    if(recLoad(&f))wrong++;
    lockTurn=~0u;
}
static void beginLoad(U turn,U mode){
    load(turn);
    if(!watch.active)return;
    signals[0]=2;flushCount=3;
    message(recReady,1,0);
    message(recBarrier,5,0);
    message(recDone,0,0);
    for(U k=0;k<11;k++)message(recOptions,5,mode==2?0:k);
    message(recReady,0,0);message(recReady,5,0);
    message(recBarrier,1,0);message(recBarrier,0,0);
    if(mode==1){message(recBarrier,5,0);signals[0]=0;signals[1]=2;}
    clockValue+=4500;
    message(recReady,1,0);
    if(recFrame(&view) || watch.reported)wrong++;
    clockValue+=500;
}
#include "WakeCases.h"
// Exercise the actual x86 clock and proxy dispatch with a simulated host.
static U clockTable[6],proxyTable[30],coreTable[234],clockData[22],proxyData,coreData;
static U clockPtr,proxyPtr,coreRunning,netCalls;
static Byte __thiscall testBusy(void *self){
    if(self!=&coreData)wrong++;
    return (Byte)coreRunning;
}
static void __thiscall testClock(void *self){
    double delta=0.0625;
    if(self!=clockData)wrong++;
    __builtin_memcpy(clockData+4,&delta,sizeof delta);
}
static void __thiscall testProxy(void *self,float delta){
    if(self!=&proxyData || delta!=0.0625f)wrong++;
    ++netCalls;
}
static int loadingCase(void){
    BackgroundView v={(Byte *)world,(Byte *)net,(Byte *)room,0};
    coreTable[0x3a4/4]=(U)testBusy;
    coreData=(U)coreTable;
    world[0x1460/4]=(U)&coreData;
    clockPtr=(U)clockData;clockData[0]=(U)clockTable;
    clockTable[2]=(U)testClock;
    proxyPtr=(U)&proxyData;proxyData=(U)proxyTable;
    proxyTable[0x74/4]=(U)testProxy;
    layout.App=rec.app;layout.Network=rec.manager;layout.GameView=0;
    layout.Clock=RVA(&clockPtr);layout.NetProxy=RVA(&proxyPtr);
    world[0]=(U)world;
    loading=(LoadingLayout){RVA(clockTable),RVA(testClock)};
    orderPath.frameSlot=RVA(proxyTable+0x74/4);orderPath.frame=RVA(testProxy);
    EXPECT(liveView((Byte *)world,&v,clockValue)==LoadStep);
    EXPECT(updateLoading((Byte *)world,&v,clockValue) && netCalls==1 && !wrong);
    coreRunning=1;
    EXPECT(!updateLoading((Byte *)world,&v,clockValue) && netCalls==1);
    coreRunning=0;
    proxyTable[0x74/4]=0;
    EXPECT(!updateLoading((Byte *)world,&v,clockValue) && netCalls==1);
    world[0]=world[0x1460/4]=0;
    orderPath.frameSlot=orderPath.frame=0;
    return 0;
}
static U lobbyRoom[4],refusals;
static int __thiscall refused(void *self,void *link,const void *data,U length){
    if(self!=lobbyRoom || link!=peer || data || length)wrong++;
    ++refusals;
    return 0;
}
static int joinCases(void){
    joinPath.slot=20;joinPath.method=RVA(refused);
    joinEnabled=recEnabled=1;
    net[2]=(U)lobbyRoom;lobbyRoom[0]=(U)world;lobbyRoom[2]=2;
    lobbyRoom[3]=room[1]=123;lobbyRoom[1]=room[2]=456;
    roster[9]=3;
    peer[1][4]=peer[3][4]=peer[4][4]=0;
    C5MLCall call={lobbyRoom,0,{(U)peer,(U)fileBytes,332},99};
    EXPECT(!joinAttempt(&call));
    load(92);EXPECT(joinAttempt(&call) && !call.result);
    message(recReady,0,0);message(recReady,5,0);
    EXPECT(joinAttempt(&call) && refusals==2 && !wrong);
    EXPECT(logged(1,92,"refused new connection during resync, turn"));
    call.args[2]=4;EXPECT(!joinAttempt(&call));
    call.args[2]=0;call.args[1]=0;EXPECT(!joinAttempt(&call));
    call.args[2]=332;call.args[1]=(U)fileBytes;
    message(recReady,2,0);
    EXPECT(!joinAttempt(&call) && watch.ready==3 && !joinWindow.room);
    load(93);message(recReady,0,0);message(recReady,2,0);
    roster[9]--;peer[5][4]=0;EXPECT(!joinAttempt(&call));
    roster[9]++;peer[5][4]=555;
    load(94);roster[2]++;EXPECT(!joinAttempt(&call));roster[2]--;
    lobbyRoom[3]=room[1]=124;EXPECT(!joinAttempt(&call));
    load(95);clockValue+=600001;EXPECT(!joinAttempt(&call));
    // Full DX9 configuration uses the game frame callback for recovery.
    load(96);clockValue+=200;
    layout.App=rec.app;layout.GameView=24;world[0]=(U)address(layout.GameView);
    C5MLCall frame={world,0,{0},1};
    bg.seen=1;bg.probe=clockValue;
    world[0x6f4/4]=1;
    EXPECT(!gameFrame(&frame) && recProbe!=clockValue);
    world[0x6f4/4]=0;
    EXPECT(!gameFrame(&frame) && recProbe==clockValue);
    bg.seen=world[0]=0;
    joinEnabled=recEnabled=0;joinWindow.room=0;watch.active=0;
    net[2]=room[1]=room[2]=logCount=0;roster[9]=6;
    for(U i=1;i<6;i++)peer[i][4]=111*i;
    EXPECT(refusals==2 && !wrong);
    return 0;
}
__declspec(dllexport) int recoveryCases(void){
    exe=(Byte *)world;
    recThread=GetCurrentThreadId();
    room[0]=(U)world;room[8]=(U)roster;roster[9]=6;
    for(U i=1;i<6;i++){peer[i][4]=111*i;peer[i][5]=i;}
    net[0]=(U)room;netPtr=(U)net;appPtr=(U)world;
    world[0x6f0/4]=(U)world;view.self=world;
    rec.slots[RecFull]=16;rec.session=0;rec.manager=RVA(&netPtr);rec.app=RVA(&appPtr);
    rec.lookup=RVA(findConnection);rec.counters=RVA(signals);
    rec.turnLock=RVA(&lockTurn);rec.flushCount=RVA(&flushCount);
    int joinResult=joinCases();if(joinResult)return joinResult;

    // The local channel differs from the slot. The real Flush counter
    // must not change even if the host is the only one answering.
    flushPath=(FlushLayout){12,0,0,16};
    peer[0][4]=91;
    U noop[12]={(U)address(16)};
    C5MLCall outgoing={room,0,{(U)noop,91,1},0};
    C5MLCall poll={room,address(12),{0},0};
    recEnabled=1;
    EXPECT(!flushPoll(&poll) && !flushLocal(&outgoing));
    load(77);flushCount=1;
    for(U i=0;i<127;i++)EXPECT(!flushPoll(&poll));
    EXPECT(!testYields && !flushPoll(&poll) && testYields==1);
    for(U i=0;i<8;i++)EXPECT(!flushLocal(&outgoing));
    for(U i=0;i<10000;i++)EXPECT(flushLocal(&outgoing));
    EXPECT(logged(1,77,"resync local ready burst, turn") && flushCount==1);
    outgoing.args[1]=111;EXPECT(!flushLocal(&outgoing));outgoing.args[1]=91;
    noop[4]=0x7b;EXPECT(!flushLocal(&outgoing));noop[4]=0;
    noop[0]++;EXPECT(!flushLocal(&outgoing));noop[0]--;
    roster[2]++;EXPECT(!flushLocal(&outgoing));roster[2]--;
    clockValue+=1250;EXPECT(!flushLocal(&outgoing) && flushLocal(&outgoing));
    clockValue+=8750;
    for(U i=0;i<127;i++)EXPECT(!flushPoll(&poll));
    EXPECT(testYields==1 && !flushPoll(&poll) && !flushPoll(&poll) && testYields==3);
    EXPECT(logged(2,1,"resync waiting after 10s, flush replies"));
    roster[2]=1;EXPECT(!flushPoll(&poll) && !flushGuard.paced && testYields==3);
    roster[2]=0;
    for(U i=0;i<128;i++)EXPECT(!flushPoll(&poll));
    EXPECT(testYields==4 && flushGuard.paced);
    for(U i=0;i<10;i++){clockValue+=1000;EXPECT(!flushPoll(&poll));}
    EXPECT(testYields==4 && !flushGuard.paced && flushGuard.filtered==10001);
    for(U i=0;i<127;i++)EXPECT(!flushPoll(&poll));
    EXPECT(testYields==5 && flushGuard.paced);
    for(U i=0;i<25;i++){clockValue+=10;EXPECT(!flushPoll(&poll));}
    EXPECT(testYields==29 && !flushGuard.paced);
    flushCount=6;
    EXPECT(!flushLocal(&outgoing) && !flushPoll(&poll) && !flushGuard.active);
    EXPECT(logged(3,10001,"resync local ready duplicates suppressed"));
    flushCount=1;
    EXPECT(!flushPoll(&poll) && flushGuard.active);
    poll.args[0]=1;EXPECT(!flushPoll(&poll) && !flushGuard.active);
    poll.args[0]=0;poll.caller=0;EXPECT(!flushPoll(&poll) && !flushGuard.active);
    poll.caller=address(12);
    load(78);
    for(U i=0;i<150;i++){clockValue+=2;EXPECT(!flushPoll(&poll));}
    EXPECT(testYields==29);
    message(recReady,0,0);
    EXPECT(!flushPoll(&poll) && !flushGuard.active && !flushLocal(&outgoing));
    flushCount=logCount=peer[0][4]=0;
    // Only the original host, during its own reload, before local Ready.
    BackgroundView bgView={(Byte *)world,(Byte *)net,(Byte *)room,0};
    recEnabled=1;
    load(7);EXPECT(!hostLoading(&bgView,clockValue));
    int loadingResult=loadingCase();
    if(loadingResult)return loadingResult;
    EXPECT(hostLoading(&bgView,clockValue));
    message(recReady,2,0);
    EXPECT(hostLoading(&bgView,clockValue+75000));
    EXPECT(!hostLoading(&bgView,clockValue+600001));
    roster[9]--;EXPECT(!hostLoading(&bgView,clockValue));roster[9]++;
    roster[2]=1;EXPECT(!hostLoading(&bgView,clockValue));roster[2]=0;
    net[74]=1;EXPECT(!hostLoading(&bgView,clockValue));net[74]=0;
    message(recReady,0,0);EXPECT(!hostLoading(&bgView,clockValue));
    recEnabled=loading.tick=0;
    // Six players, first guest ready at 6578 ms with three Flush replies.
    load(8);EXPECT(watch.active);
    clockValue+=6578;flushCount=3;message(recReady,3,0);
    clockValue+=32;
    for(U k=0;k<11;k++)message(recOptions,4,k);
    flushCount=6;message(recReady,3,0);
    EXPECT(watch.ready==1 && watch.seen[3]);
    U order[]={0,4,1,5,2},ms[]={11532,12469,13000,13969,15422};
    for(U i=0;i<5;i++){clockValue=watch.started+ms[i];message(recReady,order[i],0);}
    for(U i=0;i<6;i++)if(i!=4)message(recBarrier,i,0);
    signals[0]=5;clockValue+=5000;
    EXPECT(!recFrame(&view) && watch.reported==REC_EARLY && watch.active);
    clockValue+=5000;
    EXPECT(!recFrame(&view) && signals[0]==5 && flushCount==6 && watch.barriers==5);
    message(recBarrier,4,0);EXPECT(watch.barriers==6);
    message(recDone,0,0);EXPECT(!watch.active);
    for(U i=2;i<=4;i++)peer[i][4]=0;
    roster[9]=3;
    beginLoad(10,0);EXPECT(watch.active && !watch.reported && watch.ready==3);
    EXPECT(!recFrame(&view) && watch.reported==REC_EARLY);
    beginLoad(10,1);EXPECT(!recFrame(&view) && watch.reported==REC_RNG);
    beginLoad(12,1);message(recDone,1,0);EXPECT(!recFrame(&view) && !watch.active);
    beginLoad(13,2);EXPECT(!recFrame(&view) && !watch.reported);
    beginLoad(14,0);peer[1][4]++;EXPECT(!recFrame(&view) && !watch.active);
    beginLoad(15,0);roster[9]--;EXPECT(!recFrame(&view) && !watch.active);roster[9]++;
    beginLoad(18,0);roster[2]=1;EXPECT(!recFrame(&view) && !watch.active);
    beginLoad(19,0);EXPECT(!watch.active);roster[2]=0;
    net[74]=1;beginLoad(20,0);EXPECT(!watch.active);net[74]=0;
    beginLoad(21,1);signals[1]=0;EXPECT(!recFrame(&view) && !watch.reported);
    beginLoad(22,0);signals[6]=1;EXPECT(!recFrame(&view) && !watch.active);
    beginLoad(23,0);watch.entered[0]=0;EXPECT(!recFrame(&view) && !watch.reported);
    beginLoad(24,0);clockValue+=REC_WINDOW;EXPECT(!recFrame(&view) && !watch.active);
    EXPECT(!wrong && !logCount);
    int test=wakeCases();
    return test?1000+test:0;
}
