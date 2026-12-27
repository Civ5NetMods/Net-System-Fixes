#pragma once
static OrderedSliceV1 snap;
static void prepareOrder(U turn){
    setupRng(turn,5,1);
    orderWanted=1;
    testSlice=&snap;
    signals[2]=35;signals[3]=4;signals[4]=257;
    snap=(OrderedSliceV1){.size=sizeof snap,.thread=recThread,.session=recSession,
        .counter=(U)(signals+3),.host=watch.host,.n=5,.step=35,.pos=4,
        .clean=5,.members={47,0},.seen={45,0},.last=clockValue+969};
}
static int orderedCases(void){
    // Four signals, still waiting for the old Maya signal. No ack yet.
    prepareOrder(81);
    advanceWake(1000);EXPECT(!deliveries && snap.mode==SlicePrepare);
    advanceWake(32);EXPECT(!deliveries);
    snap.ack=snap.ticket;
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
    prepareOrder(91);advanceWake(1000);snap.ack=snap.ticket;
    signals[4]=256;advanceWake(250);EXPECT(!deliveries && snap.mode==SlicePrepare);
    snap.seen[0]=46;advanceWake(32);EXPECT(deliveries==1 && snap.mode==SliceRestart);
    advanceWake(1100);EXPECT(!snap.mode && !orderStage && deliveries==1);
    localResponse();advanceWake(100);EXPECT(deliveries==5);
    prepareOrder(92);testSlice=0;advanceWake(1000);EXPECT(deliveries==1 && !orderStage);
    prepareOrder(93);snap.thread++;advanceWake(1000);EXPECT(deliveries==1 && !orderStage);
    message(recDone,0,0);EXPECT(!watch.active && !wake.phase);
    orderWanted=0;testSlice=0;
    return 0;
}
