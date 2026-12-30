#pragma once
static U repeats;
static void __thiscall repeatNotify(void *sender,void *msg,U seat){
    U *m=msg;
    if(sender!=net || seat!=4 || m[12]!=3 || m[4]!=0x22 || m[7]!=~0u ||
       m[0]!=(U)address(turnPath.table[TurnReady]) || !wakeBusy || retry.session ||
       recoveryCanToggle() || refs || recFrame(&view))wrong++;
    repeats++;
}
static void receiveTurn(U type,U from,U id){
    U m[13]={(U)address(turnPath.table[type]),1,0,0,
             type==TurnCancel?0x88u:type==TurnReady?0x22u:0x87u,0,0,from};
    m[12]=id;
    C5MLCall f={m,0,{(U)room},0};
    if(turnMessage(&f))wrong++;
    if(type==TurnFinal){
        ((Byte *)marks[id])[16]=1;marks[id][5]=gameTurn;
    }else ((Byte *)marks[id])[15]=type==TurnReady;
}
static void originalTurn(U id,int foreign){
    U m[13]={(U)address(turnPath.table[TurnReady]),1,0,0,0x22,~0u,~0u,~0u,0,0,1,0,id};
    C5MLCall f={room,address(turnPath.broadcastReturn+foreign),{(U)m,1},0};
    if(turnBroadcast(&f))wrong++;
    m[12]=0;
}
static void prepareTurn(U turn,U mode){
    turnStop();watch.active=0;turnEnabled=orderEnabled=1;
    gameTurn=turn;clockValue=~0u-2500;
    gameSeat=roster[1]=roster[2]=0;roster[9]=6;
    world[17]=(U)testNotify;world[19]=(U)testNotify;
    rngPath.players=RVA(marks);rngPath.broadcast=RVA(testNotify);
    wakePath.notify=RVA(repeatNotify);
    turnPath=(TurnLayout){{128,152,176},{0},200};
    for(U i=0;i<6;i++){
        peer[i][4]=111*(i+1);peer[i][5]=i;
        ((Byte *)marks[i])[15]=1;((Byte *)marks[i])[16]=0;
        marks[i][5]=turn-1;
    }
    receiveTurn(TurnCancel,mode==1?1:3,3);
    if(mode==2)receiveTurn(TurnCancel,5,5);
    clockValue+=mode==3?251:62;
    if(mode==4)receiveTurn(TurnReady,3,3);
    if(mode!=5)originalTurn(3,mode==6);
    originalTurn(5,0);
    if(mode!=7)receiveTurn(TurnReady,0,3);
    receiveTurn(TurnReady,0,5);
    for(U i=0;i<6;i++)if(i!=(mode==8?3u:mode==9?0u:4u))
        receiveTurn(TurnFinal,i,i);
}
static void burst(U start,U n){
    for(U i=0;i<n;i++){
        if(i)clockValue+=1000;
        sliceDispatch(4,start+i);
    }
}
static int turnCases(void){
    static const U steps[]={0,109,187,296,375,468,546,640,718,828,906,1015,1093,1187,
        1265,1359,1437,1546,1640,1750,1859,1968,2046,2140,2218,2296,2406,2484,2578,
        2656,2765,2843,2953,3046,3140,3218,3359,3500,3609,3687,3812,3937,4062,4093,
        4250,4328,4421,4500,4609,4718,4843,4984,5031};
    U before=logCount;
    prepareTurn(42,0);
    ((Byte *)marks[4])[16]=1; // prior turn
    EXPECT(retry.session && retry.waiting==4);
    U base=clockValue;
    for(U i=0;i<sizeof steps/sizeof *steps;i++){
        clockValue=base+steps[i];
        sliceDispatch(4,16288+i);
        EXPECT(!repeats && !recFrame(&view));
    }
    EXPECT(repeats==1 && logged(before+1,42,"retried timer readiness, turn"));
    prepareTurn(42,0);burst(1,8);advanceWake(0);
    EXPECT(repeats==1 && !retry.session);
    for(U mode=1;mode<=9;mode++){
        prepareTurn(1000+mode,mode);burst(1,7);advanceWake(0);
        EXPECT(repeats==1);
    }
    for(U i=0;i<15;i++){
        prepareTurn(1100+i,0);
        burst(1,6);EXPECT(retry.due);
        switch(i){
        case 0:receiveTurn(TurnFinal,4,4);break;
        case 1:receiveTurn(TurnCancel,3,3);break;
        case 2:message(recBarrier,1,0);break;
        case 3:load(1103);break;
        case 4:gameTurn++;break;
        case 5:gameSeat++;break;
        case 6:roster[2]++;break;
        case 7:roster[9]--;break;
        case 8:peer[5][4]++;break;
        case 9:((Byte *)marks[2])[15]=0;break;
        case 10:marks[3][5]--;break;
        case 11:marks[4][5]=gameTurn;break;
        case 12:clockValue+=1001;break;
        case 13:world[17]=0;break;
        case 14:world[19]=0;break;
        }
        advanceWake(0);EXPECT(repeats==1);
    }
    EXPECT(logCount==before+1);
    prepareTurn(1200,0);advanceWake(30000);
    for(U i=0;i<10;i++){
        clockValue+=900;sliceDispatch(1,i);sliceDispatch(4,1);advanceWake(0);
    }
    EXPECT(repeats==1);
    burst(2,5);clockValue+=1001;burst(7,5);advanceWake(0);
    EXPECT(repeats==1);
    clockValue+=1000;burst(13,5);advanceWake(0);
    EXPECT(repeats==1);
    advanceWake(1000);EXPECT(repeats==1);
    sliceDispatch(4,18);advanceWake(0);
    EXPECT(repeats==2 && !wrong && !refs);
    return 0;
}
