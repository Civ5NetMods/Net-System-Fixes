#pragma once
static U aiTurn,deliveries,sequence[10],wrongOwner,reenter;
static U marks[64][6],gameMethods[6],gameObject,gameContext,gameTurn,gameSeat,refs,aiSent;
static U changeTurnAfter;
static U __thiscall testLocal(void *p){
    if(p!=net)wrong++;
    return roster[2]+wrongOwner;
}
static U *__thiscall testBuild(void *self,U id){
    U *m=self;
    m[0]=(U)world;m[4]=0x72;m[12]=id;
    ((Byte *)m)[4]=1;
    return m;
}
static void __thiscall testNotify(void *sender,void *msg,U seat){
    if(orderStage && traceSlice.mode!=SliceRestart)wrong++;
    U *m=msg;
    if(sender!=net || m[12]!=roster[1] || !wakeBusy || m[4]!=0x72 || deliveries>=10)wrong++;
    if(deliveries<10)sequence[deliveries++]=seat;
    if(deliveries==changeTurnAfter)gameTurn++;
    if(recoveryCanToggle())wrong++;
    if(reenter){clockValue+=120;if(recFrame(&view))wrong++;}
}
static void options(U id){
    for(U i=0;i<11;i++)message(recOptions,id,i);
    message(recOptions,id,0xdfa69818u);
}
static void setupWake(U turn,U lag){
    roster[9]=6;
    for(U i=0;i<6;i++){peer[i][4]=111*(i+1);peer[i][5]=i;}
    deliveries=0;
    aiTurn=gameTurn=turn;gameSeat=roster[1];
    load(turn);
    flushCount=3;
    message(recReady,3,0);
    clockValue+=32;options(lag);
    flushCount=6;
    for(U i=0;i<6;i++)if(i!=3)message(recReady,i,0);
    for(U i=0;i<6;i++)if(i!=lag){
        options(i);message(recBarrier,i,0);
    }
    signals[0]=5;clockValue+=5000;
    if(recFrame(&view) || deliveries || watch.reported!=REC_EARLY)wrong++;
}
static void advanceWake(U ms){
    clockValue+=ms;if(recFrame(&view))wrong++;
}
static void localResponse(void){
    message(recReady,roster[1],0);
    signals[0]=signals[1]=0;((Byte *)signals)[22]=0;aiTurn=~0u;
    options(roster[1]);
}
static void groupResponse(void){
    for(U i=0;i<6;i++)if(i!=roster[1] && i!=4)options(i);
}
static U *__cdecl testGame(U *out){++refs;*out=(U)&gameObject;return out;}
static void __stdcall dropGame(U *g){if(g!=&gameObject || !refs)wrong++;else --refs;}
static U __stdcall testSeat(U *g){if(g!=&gameObject)wrong++;return gameSeat;}
static U __stdcall testTurn(U *g){if(g!=&gameObject)wrong++;return gameTurn;}
static void __cdecl testAI(void){
    if(!wakeBusy || wake.phase!=WakeLast || aiSent++ || wake.acks!=roster[9] ||
       signals[0] || signals[1] || refs)wrong++;
    advanceWake(120);
}
static void beginRng(U turn,U n,U missing){
    roster[9]=flushCount=n;
    aiTurn=gameTurn=turn;gameSeat=roster[1];aiSent=deliveries=signals[8]=0;
    for(U i=0;i<6;i++){
        peer[i][4]=(i==4 && n==5)?0:111*(i+1);
        marks[i][1]=turn;((Byte *)marks[i])[14]=i!=missing;
    }
    load(turn);
    for(U i=0;i<6;i++)if(peer[i][4]){message(recReady,i,0);options(i);}
    for(U i=0;i<6;i++)if(peer[i][4])message(recBarrier,i,0);
    signals[1]=n-1;
}
static void setupRng(U turn,U n,U missing){
    beginRng(turn,n,missing);
    advanceWake(5000);
    if(deliveries || aiSent || watch.reported!=REC_RNG)wrong++;
}
static void retryRng(U turn){
    setupRng(turn,5,5);advanceWake(1000);
    localResponse();advanceWake(100);
    for(U i=1;i<=3;i++)options(i);
}
#include "OrderedCases.h"
#include "ReadyDropCases.h"
#include "TurnCases.h"
static int wakeCases(void){
    world[17]=(U)testNotify;
    gameObject=(U)gameMethods;gameContext=(U)testGame;
    gameMethods[1]=(U)dropGame;gameMethods[3]=(U)testSeat;gameMethods[5]=(U)testTurn;
    wakePath=(WakeLayout){RVA(testLocal),RVA(testBuild),RVA(testNotify),RVA(&aiTurn),RVA(testNotify),
                          RVA(testGame),RVA(&gameContext)};
    rec.slots[RecReady]=16;wakeEnabled=1;
    setupWake(30,4);reenter=1;
    advanceWake(100);EXPECT(deliveries==1 && sequence[0]==0 && signals[0]==5);
    localResponse();advanceWake(100);EXPECT(deliveries==5 && sequence[4]==5);
    for(U i=1;i<=3;i++)options(i);
    advanceWake(10000);EXPECT(deliveries==5 && wake.phase==WakeGroup);
    for(U i=0;i<11;i++)message(recOptions,5,i);
    advanceWake(100);EXPECT(deliveries==5);
    message(recOptions,5,0xdfa69818u);advanceWake(100);
    EXPECT(deliveries==6 && sequence[5]==4 && wake.phase==WakeLast);
    options(4);
    for(U i=0;i<6;i++)message(recBarrier,i,0);
    EXPECT(wake.fresh==6 && wake.phase==WakeFollow && recoveryCanToggle());
    EXPECT(!logCount);
    message(recDone,0,0);EXPECT(!watch.active && !wake.phase);
    EXPECT(logged(1,30,"recovery barrier completed, turn"));
    reenter=0;
    setupWake(30,4);advanceWake(300);EXPECT(!deliveries && !wake.phase);
    setupWake(31,4);message(recBarrier,4,0);advanceWake(300);EXPECT(!deliveries);
    setupWake(32,4);signals[1]=1;advanceWake(300);EXPECT(!deliveries);
    setupWake(33,4);advanceWake(100);advanceWake(16000);EXPECT(deliveries==1 && !wake.phase);
    EXPECT(logged(2,33,"recovery timed out, turn"));
    setupWake(34,4);advanceWake(100);localResponse();signals[0]=5;advanceWake(100);
    EXPECT(deliveries==1 && !wake.phase);
    EXPECT(logged(3,34,"recovery interrupted, turn"));
    setupWake(35,4);advanceWake(100);localResponse();advanceWake(100);groupResponse();
    peer[4][4]++;advanceWake(100);EXPECT(deliveries==5 && !wake.phase);
    setupWake(36,4);advanceWake(100);localResponse();advanceWake(100);options(1);options(1);
    advanceWake(100);EXPECT(!wake.phase && deliveries==5);
    setupWake(37,4);advanceWake(100);localResponse();advanceWake(100);groupResponse();
    message(recBarrier,2,0);advanceWake(100);EXPECT(!wake.phase && deliveries==5);
    setupWake(38,4);wrongOwner=1;advanceWake(100);wrongOwner=0;EXPECT(!deliveries);
    setupWake(39,4);advanceWake(100);localResponse();advanceWake(100);groupResponse();
    advanceWake(16000);EXPECT(!wake.phase && deliveries==5);
    setupWake(40,4);flushCount=5;advanceWake(100);EXPECT(!deliveries);
    setupWake(41,4);advanceWake(100);localResponse();advanceWake(100);groupResponse();
    load(42);advanceWake(100);EXPECT(deliveries==5 && wake.phase==WakeWatch);
    setupWake(43,4);advanceWake(100);localResponse();advanceWake(100);groupResponse();
    aiTurn=43;advanceWake(100);EXPECT(!wake.phase && deliveries==5);
    setupWake(44,4);options(4);advanceWake(100);EXPECT(!deliveries);
    setupWake(45,4);message(recReady,3,0);advanceWake(100);EXPECT(!deliveries);
    setupWake(46,4);advanceWake(100);options(0);advanceWake(100);
    EXPECT(!wake.phase && deliveries==1);
    roster[1]=roster[2]=2;
    setupWake(47,4);advanceWake(100);localResponse();advanceWake(100);groupResponse();advanceWake(100);
    EXPECT(deliveries==6 && sequence[0]==2 && sequence[1]==0 && sequence[5]==4);
    roster[1]=roster[2]=0;
    setupWake(49,4);world[17]=0;advanceWake(100);EXPECT(!deliveries && !wake.phase);
    world[17]=(U)testNotify;
    setupWake(50,4);advanceWake(100);localResponse();advanceWake(100);
    for(U i=0;i<11;i++)message(recOptions,2,i);
    message(recOptions,2,111);advanceWake(100);EXPECT(deliveries==5 && !wake.phase);
    setupWake(51,4);advanceWake(100);localResponse();advanceWake(100);
    groupResponse();roster[9]=5;advanceWake(100);EXPECT(deliveries==5 && !wake.phase);
    // Three players, sparse seats. No new input from the lagging guest until last.
    roster[9]=3;peer[2][4]=peer[3][4]=peer[5][4]=0;deliveries=0;
    load(52);gameSeat=0;gameTurn=aiTurn=52;flushCount=3;
    message(recReady,1,0);options(4);message(recReady,0,0);message(recReady,4,0);
    options(1);options(0);message(recBarrier,1,0);message(recBarrier,0,0);signals[0]=2;
    advanceWake(5000);advanceWake(100);localResponse();advanceWake(100);
    EXPECT(deliveries==2 && sequence[1]==1);options(1);advanceWake(100);
    EXPECT(deliveries==3 && sequence[2]==4);options(4);
    message(recBarrier,0,0);message(recBarrier,4,0);message(recBarrier,1,0);
    EXPECT(wake.fresh==3 && wake.phase==WakeFollow);
    message(recDone,0,0);
    // Early options still work without the RNG sender, but require a live
    // matching game before the local retry and before each remote delivery.
    setupWake(201,4);gameTurn++;advanceWake(100);EXPECT(!deliveries && !wake.phase);
    setupWake(202,4);gameSeat++;advanceWake(100);EXPECT(!deliveries && !wake.phase);
    setupWake(203,4);advanceWake(100);localResponse();gameTurn++;advanceWake(100);
    EXPECT(deliveries==1 && !wake.phase);
    setupWake(204,4);advanceWake(100);localResponse();changeTurnAfter=2;advanceWake(100);
    EXPECT(deliveries==2 && !wake.phase);changeTurnAfter=0;
    setupWake(205,4);gameContext=0;advanceWake(100);EXPECT(!deliveries && !wake.phase);
    gameContext=(U)testGame;
    setupWake(206,4);EXPECT(recoveryCanToggle());advanceWake(100);
    EXPECT(deliveries==1 && !recoveryCanToggle());
    clockValue+=WakeTimeout;EXPECT(!recoveryCanToggle());
    clockValue++;EXPECT(recoveryCanToggle());
    clockValue+=610000;EXPECT(recoveryCanToggle());advanceWake(100);
    EXPECT(!watch.active && !wake.phase && deliveries==1);
    wakeEnabled=0;setupWake(48,4);advanceWake(100);EXPECT(!deliveries && !wake.phase);
    world[19]=world[21]=(U)testNotify;
    rngPath=(RngLayout){RVA(testAI),RVA(marks),
                        RVA(testNotify),RVA(world+21),RVA(testNotify)};
    setupRng(53,5,5);advanceWake(1200);EXPECT(!deliveries && !wake.phase);
    rngEnabled=1;
    setupWake(54,4);advanceWake(1200);EXPECT(!deliveries);
    U beforeRng=logCount;
    setupRng(55,5,5);advanceWake(900);EXPECT(!deliveries && wake.rngSlot==5);
    advanceWake(100);EXPECT(deliveries==1 && signals[1]==4);
    localResponse();advanceWake(100);
    EXPECT(deliveries==5 && sequence[4]==5 && !aiSent);
    for(U i=1;i<=3;i++)options(i);
    advanceWake(1100);EXPECT(wake.acks==4 && !aiSent);
    for(U i=0;i<11;i++)message(recOptions,5,i);
    advanceWake(100);EXPECT(!aiSent);
    message(recOptions,5,0xdfa69818u);advanceWake(100);advanceWake(100);
    EXPECT(aiSent==1 && wake.phase==WakeLast && !signals[1] && aiTurn==~0u);
    for(U i=0;i<6;i++)if(i!=4)message(recBarrier,i,0);
    EXPECT(wake.fresh==5 && wake.phase==WakeFollow && watch.active);
    EXPECT(logCount==beforeRng);
    message(recDone,0,0);EXPECT(!watch.active && !wake.phase);
    EXPECT(logged(beforeRng+1,55,"recovery barrier completed, turn"));
    setupRng(55,5,5);advanceWake(1100);EXPECT(!deliveries);
    wakeEnabled=1;
    setupRng(56,6,3);advanceWake(1000);localResponse();advanceWake(100);
    for(U i=1;i<6;i++)options(i);
    advanceWake(100);EXPECT(deliveries==6 && aiSent==1);
    advanceWake(16000);EXPECT(!wake.phase && aiSent==1);
    setupRng(57,5,0);advanceWake(1000);EXPECT(!deliveries);
    setupRng(58,5,1);signals[1]--;advanceWake(1000);EXPECT(!deliveries);
    setupRng(59,5,1);marks[3][1]--;advanceWake(1000);EXPECT(!deliveries);
    setupRng(60,5,1);signals[8]=1;advanceWake(1000);EXPECT(!deliveries);
    setupRng(61,5,1);((Byte *)marks[2])[14]=0;advanceWake(1000);EXPECT(!deliveries);
    setupRng(62,5,1);message(recDone,3,0);advanceWake(1000);EXPECT(!deliveries);
    setupRng(63,5,1);gameSeat=2;advanceWake(1000);EXPECT(!deliveries);
    setupRng(64,5,1);gameTurn--;advanceWake(1000);EXPECT(!deliveries);
    setupRng(65,5,1);((Byte *)marks[1])[14]=1;advanceWake(1000);EXPECT(!deliveries);
    setupRng(66,5,1);wake.first[2]--;advanceWake(1000);EXPECT(!deliveries);
    retryRng(67);options(5);signals[1]=1;advanceWake(100);EXPECT(!aiSent && !wake.phase);
    retryRng(68);options(5);peer[2][4]++;advanceWake(100);EXPECT(!aiSent && !wake.phase);
    retryRng(69);options(1);advanceWake(100);EXPECT(!aiSent && !wake.phase);
    retryRng(70);options(5);marks[5][1]--;advanceWake(100);EXPECT(!aiSent && !wake.phase);
    retryRng(71);options(5);advanceWake(16000);EXPECT(!aiSent && !wake.phase);
    retryRng(72);options(5);message(recBarrier,1,0);advanceWake(100);EXPECT(!aiSent && !wake.phase);
    retryRng(73);options(5);gameTurn++;advanceWake(100);EXPECT(!aiSent && !wake.phase);
    retryRng(74);options(5);world[19]=0;advanceWake(100);EXPECT(!aiSent && !wake.phase);
    world[19]=(U)testNotify;world[21]=0;
    setupRng(75,5,1);advanceWake(1100);EXPECT(!deliveries);
    world[21]=(U)testNotify;
    // Same 3/5 -> 4/5 sequence with and without a frame at five seconds.
    for(U trial=0;trial<5;trial++){
        beginRng(210+trial,5,5);
        signals[1]=3;((Byte *)marks[2])[14]=0;
        if(trial==1)clockValue+=5000;else advanceWake(5000);
        EXPECT(!watch.reported && !deliveries && wake.phase==WakeWatch);
        clockValue+=trial==4?9300:200;
        signals[1]=4;((Byte *)marks[2])[14]=1;
        advanceWake(100);EXPECT(watch.reported==REC_RNG && wake.rngSlot==5);
        if(trial==2){signals[1]++;((Byte *)marks[5])[14]=1;}
        if(trial==3)peer[2][4]++;
        advanceWake(900);EXPECT(!deliveries);
        advanceWake(100);advanceWake(1000);
        EXPECT(deliveries==(trial<2) && !aiSent);
        if(trial==4)EXPECT(!wake.phase);
    }
    beginRng(215,5,5);signals[1]=3;advanceWake(5000);
    advanceWake(10100);EXPECT(!wake.phase && !watch.reported);
    signals[1]=4;advanceWake(1100);EXPECT(!deliveries && !watch.reported);
    int err=orderedCases();if(err)return 1000+err;
    err=dropCases();if(err)return 2000+err;
    err=turnCases();if(err)return 3000+err;
    EXPECT(!refs);
    EXPECT(!wrong);
    return 0;
}
