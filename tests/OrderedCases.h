#pragma once
#define snap traceSlice
static void prepareOrder(U turn){
    setupRng(turn,5,1);
    orderEnabled=1;orderPath.count=RVA(signals+3);
    signals[2]=35;signals[3]=4;signals[4]=257;
    snap=(SliceState){.thread=recThread,.session=recSession,
        .counter=(U)(signals+3),.host=watch.host,.n=5,.step=35,.pos=4,
        .clean=5,.members={47,0},.seen={45,0},.last=clockValue+969};
}
static U polls;
static C5MLCooperative frameCall;
static void sliceDispatch(U slot,U seq){
    U msg[13]={0};msg[0]=(U)address(orderPath.table);msg[4]=0x73;msg[7]=slot;msg[12]=seq;
    C5MLCooperative input={{msg,0,{(U)room},0},1};
    if(orderSignal(&input.call))wrong++;
    if(++signals[3]==roster[9]){signals[3]=0;signals[2]++;signals[4]=256;}
}
static void __thiscall originalNetwork(void *m,U dt){
    if(m!=net || dt!=0x3c800000u || !pollDepth || recoveryCanToggle())wrong++;
    ++polls;
    if(polls==1){
        if(!orderFrame(&frameCall.call))wrong++;
        sliceDispatch(5,35);
    }
    if(polls==2)for(U i=1;i<6;i++)if(i!=4)sliceDispatch(i,36);
}
static int orderedCases(void){
    // Full host-only run, with no accelerator or provider DLL.
    prepareOrder(79);
    sliceClear();
    orderPath.poll=RVA(originalNetwork);orderPath.table=RVA(world+20);
    polls=0;signals[2]=30;signals[3]=0;
    frameCall=(C5MLCooperative){{room,0,{0x3c800000u},0},1};
    clockValue+=900;
    for(U step=30;step<35;step++)for(U seat=0;seat<6;seat++)if(seat!=4)sliceDispatch(seat,step);
    signals[4]=257;
    for(U i=0;i<4;i++)sliceDispatch(i,35);
    EXPECT(snap.clean==5 && snap.pos==4 && snap.seen[0]==15);
    EXPECT(!orderFrame(&frameCall.call) && !polls);
    advanceWake(100);EXPECT(!deliveries && snap.mode==SlicePrepare);
    EXPECT(orderFrame(&frameCall.call) && polls==1 && snap.ack && !snap.pos && snap.step==36);
    EXPECT(orderFrame(&frameCall.call) && polls==2 && snap.pos==4 && snap.seen[0]==46);
    advanceWake(125);EXPECT(deliveries==1 && snap.mode==SliceRestart && !pollDepth);
    signals[2]=signals[3]=0;localResponse();
    sliceDispatch(1,37);
    EXPECT(orderFrame(&frameCall.call) && polls==3 && snap.mode==SliceRestart);
    advanceWake(110);EXPECT(deliveries==5 && !snap.mode && !orderStage && !pollDepth);
    EXPECT(!orderFrame(&frameCall.call) && polls==3);
    prepareOrder(80);advanceWake(1000);frameCall.available=0;
    EXPECT(!orderFrame(&frameCall.call) && snap.mode==SlicePrepare && !snap.ack && polls==3);
    advanceWake(18);EXPECT(!deliveries && orderStage==SlicePrepare);
    EXPECT(!orderFrame(&frameCall.call) && !snap.ack);
    advanceWake(982);EXPECT(deliveries==1 && !orderStage && polls==3);
    frameCall.available=1;
    // Four signals, still waiting for the old Maya signal. No ack yet.
    prepareOrder(81);
    advanceWake(1000);EXPECT(!deliveries && snap.mode==SlicePrepare);
    advanceWake(32);EXPECT(!deliveries);
    snap.ack=1;
    // The local step completes and the next group contains only guests.
    snap.step=signals[2]=36;signals[4]=256;snap.seen[0]=46;snap.last=clockValue;
    advanceWake(124);EXPECT(!deliveries);
    advanceWake(16);EXPECT(deliveries==1 && snap.mode==SliceRestart && !sequence[0]);
    signals[2]=signals[3]=0;localResponse();
    advanceWake(64);EXPECT(deliveries==1 && snap.mode==SliceRestart);
    advanceWake(46);EXPECT(deliveries==5 && !snap.mode && !orderStage && !aiSent);
    for(U i=1;i<=5;i++)if(i!=4)options(i);
    advanceWake(100);EXPECT(aiSent==1 && wake.phase==WakeLast);
    for(U i=0;i<6;i++)if(i!=4)message(recBarrier,i,0);
    message(recDone,0,0);EXPECT(!watch.active && !orderStage);
    prepareOrder(82);advanceWake(1000);peer[1][4]++;
    advanceWake(32);EXPECT(!deliveries && !snap.mode && !wake.phase);
    prepareOrder(83);advanceWake(1000);signals[1]=5;
    advanceWake(32);EXPECT(!deliveries && !snap.mode && !wake.phase);
    prepareOrder(84);advanceWake(1000);message(recDone,1,0);
    EXPECT(!deliveries && !snap.mode && !watch.active);
    prepareOrder(85);advanceWake(1000);load(86);
    EXPECT(!deliveries && !snap.mode && !orderStage);
    prepareOrder(87);advanceWake(1000);advanceWake(999);
    EXPECT(!deliveries && snap.mode==SlicePrepare);
    advanceWake(16);EXPECT(deliveries==1 && !snap.mode && !orderStage);
    prepareOrder(88);snap.clean=4;advanceWake(1000);
    EXPECT(deliveries==1 && !orderStage);
    prepareOrder(89);snap.members[0]=31;advanceWake(1000);
    EXPECT(deliveries==1 && !snap.mode);
    prepareOrder(90);snap.counter++;advanceWake(1000);EXPECT(deliveries==1 && !snap.mode);
    prepareOrder(91);advanceWake(1000);snap.ack=1;
    signals[4]=256;advanceWake(250);EXPECT(!deliveries && snap.mode==SlicePrepare);
    snap.seen[0]=46;advanceWake(32);EXPECT(deliveries==1 && snap.mode==SliceRestart);
    advanceWake(1100);EXPECT(!snap.mode && !orderStage && deliveries==1);
    localResponse();advanceWake(100);EXPECT(deliveries==5);
    prepareOrder(92);orderEnabled=0;advanceWake(1000);EXPECT(deliveries==1 && !orderStage);
    prepareOrder(93);snap.thread++;advanceWake(1000);EXPECT(deliveries==1 && !orderStage);
    message(recDone,0,0);EXPECT(!watch.active && !wake.phase);
    prepareOrder(94);advanceWake(1000);EXPECT(!recoveryCanToggle());
    clockValue+=SliceBudget;EXPECT(recoveryCanToggle());
    EXPECT(!orderFrame(&frameCall.call) && !snap.mode && polls==3);
    prepareOrder(95);advanceWake(1000);roster[2]=2;
    EXPECT(!orderFrame(&frameCall.call) && !snap.mode);roster[2]=0;
    releaseSlice();sliceClear();
    prepareOrder(96);advanceWake(1000);
    signals[4]=256;snap.seen[0]=46;frameCall.available=0;
    EXPECT(!orderFrame(&frameCall.call) && !snap.ack);
    advanceWake(150);EXPECT(!deliveries);
    frameCall.available=1;
    EXPECT(orderFrame(&frameCall.call) && snap.ack && polls==4);
    frameCall.available=0;
    EXPECT(!orderFrame(&frameCall.call) && !snap.ack && polls==4);
    advanceWake(20);EXPECT(!deliveries);
    frameCall.available=1;
    EXPECT(orderFrame(&frameCall.call) && polls==5);
    advanceWake(20);EXPECT(deliveries==1 && snap.mode==SliceRestart);
    message(recDone,0,0);EXPECT(!watch.active && !wake.phase && !orderStage);
    releaseSlice();sliceClear();
    sliceSignal(1,recThread,33,3,7,0,33,7,1);
    sliceSignal(1,recThread,33,3,7,1,63,7,1);
    sliceSignal(1,recThread,33,3,7,2,2,7,1);
    EXPECT(snap.members[0]==4 && snap.members[1]==0x80000002u);
    sliceSignal(1,recThread,33,3,8,0,2,8,1);
    sliceSignal(1,recThread,33,3,8,1,2,8,1);
    EXPECT(!snap.clean);
    orderEnabled=0;
    return 0;
}
#undef snap
