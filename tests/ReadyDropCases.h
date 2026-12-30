#pragma once
static void emptyResync(U sender){
    U m[20]={0};
    m[0]=(U)world;m[4]=0x79;m[7]=sender;
    C5MLCall f={m,0,{(U)room},0};
    if(recLoad(&f))wrong++;
}
// Recorded order for turn 31. Counters emulate the stock handlers AFTER
// each observer call. No data from the departed seat is needed after Ready.
static void dropFixture(U turn,U variant){
    aiSent=deliveries=0;
    roster[9]=flushCount=6;
    for(U i=0;i<6;i++){
        peer[i][4]=111*(i+1);peer[i][5]=i;
        marks[i][1]=i==3?turn-1:turn;
    }
    gameTurn=aiTurn=turn;gameSeat=roster[1];
    signals[8]=0;
    load(turn);
    clockValue+=1235;emptyResync(roster[1]);
    if(!watch.active || (wakeTurn!=turn &&
       (wake.phase!=WakeWatch || readyDrop.phase!=DropFirst)))wrong++;
    signals[10]=0;
    message(recReady,4,0);++signals[10];
    clockValue+=344;message(recReady,3,0);++signals[10];
    clockValue+=218;message(recReady,0,0);++signals[10];
    clockValue+=454;
    if(variant!=1){peer[3][4]=0;roster[9]=5;}
    clockValue+=93;message(recReady,5,0);++signals[10];
    clockValue+=688;message(recReady,2,0);++signals[10];
    options(2);options(0);clockValue+=31;options(4);options(5);
    clockValue+=94;
    const U order[]={2,4,5,0};
    for(U i=0;i<4;i++){message(recBarrier,order[i],0);++signals[0];}
    clockValue+=31;options(1);
    if(variant==2)signals[10]--;
    if(variant==3)message(recReady,5,0);
    if(variant==4)message(recBarrier,1,0);
    if(variant==5)peer[4][4]++;
    if(variant==6)message(recOptions,2,0);
    clockValue+=4781;message(recReady,1,0);
    // Stock reinitialization clears the shared AI stamp and first barrier.
    aiTurn=~0u;signals[10]=5;signals[0]=0;signals[5]=0;
    options(1);options(0);clockValue+=32;options(4);
    clockValue+=15;options(5);clockValue+=31;
    if(variant!=7)options(2);
}
static void __cdecl dropTestAI(void){
    if(!wakeBusy || readyDrop.phase!=DropSent || aiSent++ || deliveries ||
       signals[0] || signals[1] || signals[10]!=5 || aiTurn!=~0u || refs)wrong++;
    advanceWake(120);
}
static int dropCases(void){
    rngPath.send=RVA(dropTestAI);
    load(130);EXPECT(wake.phase==WakeWatch);
    emptyResync(1);EXPECT(!wake.phase && !readyDrop.phase);
    U before=logCount;
    dropFixture(131,0);
    EXPECT(readyDrop.phase==DropSecond && readyDrop.missing==3 && !wake.phase);
    advanceWake(4999);EXPECT(!aiSent && logCount==before);
    advanceWake(100);advanceWake(1000);
    EXPECT(aiSent==1 && !deliveries && signals[10]==5 && !signals[0] && aiTurn==~0u);
    EXPECT(logged(before+1,131,"ready drop repeating host AI completion, turn"));
    EXPECT(!recoveryCanToggle());
    for(U i=0;i<6;i++)if(i!=3)message(recBarrier,i,0);
    EXPECT(recoveryCanToggle());
    message(recDone,0,0);
    EXPECT(logged(before+2,131,"ready drop barrier completed, turn") && !watch.active);
    dropFixture(131,0);advanceWake(5100);EXPECT(!aiSent);
    for(U i=1;i<=7;i++){
        dropFixture(131+i,i);advanceWake(5100);advanceWake(9000);
        EXPECT(!aiSent && !deliveries);
    }
    dropFixture(140,0);marks[5][1]--;advanceWake(5100);EXPECT(!aiSent);
    dropFixture(141,0);aiTurn=141;advanceWake(5100);EXPECT(!aiSent);
    dropFixture(142,0);message(recBarrier,0,0);advanceWake(5100);EXPECT(!aiSent);
    dropFixture(143,0);message(recDone,4,0);advanceWake(5100);EXPECT(!aiSent);
    dropFixture(144,0);signals[1]++;advanceWake(5100);EXPECT(!aiSent);
    dropFixture(145,0);peer[3][4]=123;advanceWake(5100);EXPECT(!aiSent);
    dropFixture(146,0);peer[2][4]++;advanceWake(5100);EXPECT(!aiSent);
    dropFixture(147,0);roster[9]--;advanceWake(5100);EXPECT(!aiSent);
    dropFixture(148,0);gameTurn++;advanceWake(5100);EXPECT(!aiSent);
    dropFixture(149,0);gameSeat++;advanceWake(5100);EXPECT(!aiSent);
    dropFixture(150,0);flushCount--;advanceWake(5100);EXPECT(!aiSent);
    dropFixture(151,0);advanceWake(16000);EXPECT(!aiSent);
    dropFixture(152,0);load(153);advanceWake(5100);EXPECT(!aiSent);
    dropFixture(154,0);world[19]=0;advanceWake(5100);EXPECT(!aiSent);
    world[19]=(U)testNotify;
    dropFixture(156,0);emptyResync(0);advanceWake(5100);EXPECT(!aiSent && !readyDrop.phase);
    dropFixture(155,0);advanceWake(5100);advanceWake(16000);advanceWake(100);
    EXPECT(aiSent==1 && !deliveries && !readyDrop.phase && !wrong && !refs);
    for(U trial=0;trial<5;trial++){
        dropFixture(220+trial,7);
        if(trial==1)clockValue+=5100;else advanceWake(5100);
        EXPECT(!aiSent && readyDrop.phase==DropSecond && recoveryCanToggle());
        clockValue+=trial==4?5400:100;
        options(2);
        if(trial==2)peer[2][4]++;
        if(trial==3)message(recBarrier,1,0);
        advanceWake(4900);EXPECT(!aiSent);
        advanceWake(200);advanceWake(200);
        EXPECT(aiSent==(trial<2) && !deliveries);
        if(trial<2){
            EXPECT(readyDrop.phase==DropSent && !recoveryCanToggle());
            clockValue+=WakeTimeout;EXPECT(recoveryCanToggle());
        }else EXPECT(!readyDrop.phase);
    }
    rngPath.send=RVA(testAI);
    return 0;
}
