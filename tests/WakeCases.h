#pragma once
static U aiTurn,deliveries,sequence[10],wrongOwner,reenter;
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
    U *m=msg;
    if(sender!=net || m[12]!=roster[1] || !wakeBusy || m[4]!=0x72 || deliveries>=10)wrong++;
    if(deliveries<10)sequence[deliveries++]=seat;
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
    aiTurn=turn;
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
    signals[0]=0;((Byte *)signals)[22]=0;aiTurn=~0u;
    options(roster[1]);
}
static void groupResponse(void){
    for(U i=0;i<6;i++)if(i!=roster[1] && i!=4)options(i);
}
static int wakeCases(void){
    world[17]=(U)testNotify;
    wakePath=(WakeLayout){RVA(testLocal),RVA(testBuild),RVA(testNotify),RVA(&aiTurn),RVA(testNotify)};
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
    EXPECT(wake.fresh==6 && wake.phase==WakeFollow);
    message(recDone,0,0);EXPECT(!watch.active && !wake.phase);
    reenter=0;
    setupWake(30,4);advanceWake(300);EXPECT(!deliveries && !wake.phase);
    setupWake(31,4);message(recBarrier,4,0);advanceWake(300);EXPECT(!deliveries);
    setupWake(32,4);signals[1]=1;advanceWake(300);EXPECT(!deliveries);
    setupWake(33,4);advanceWake(100);advanceWake(16000);EXPECT(deliveries==1 && !wake.phase);
    setupWake(34,4);advanceWake(100);localResponse();signals[0]=5;advanceWake(100);
    EXPECT(deliveries==1 && !wake.phase);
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
    load(52);aiTurn=52;flushCount=3;
    message(recReady,1,0);options(4);message(recReady,0,0);message(recReady,4,0);
    options(1);options(0);message(recBarrier,1,0);message(recBarrier,0,0);signals[0]=2;
    advanceWake(5000);advanceWake(100);localResponse();advanceWake(100);
    EXPECT(deliveries==2 && sequence[1]==1);options(1);advanceWake(100);
    EXPECT(deliveries==3 && sequence[2]==4);options(4);
    message(recBarrier,0,0);message(recBarrier,4,0);message(recBarrier,1,0);
    EXPECT(wake.fresh==3 && wake.phase==WakeFollow);
    message(recDone,0,0);
    wakeEnabled=0;setupWake(48,4);advanceWake(100);EXPECT(!deliveries && !wake.phase);
    EXPECT(!wrong);
    return 0;
}
