// Exercise the real callbacks with a synthetic session and local stand-ins
// for the game's save constructor, current-turn getter and ordinary send.
#define EXPECT(q) do{if(!(q))return __LINE__;}while(0)
static U world[1400],net[80],room[36],roster[10],peer[6][6],signals[11],gameObject[1],iface[6];
static U appPtr,netPtr,contextPtr,lockTurn,fileDesc[134],fileBytes[32],gameTurn;
static U sent,wrong,created,destroyed,finished;
static U *__thiscall findConnection(U *p,U i){return p==room && i<6 && peer[i][4]?peer[i]:0;}
static U __stdcall testTurn(U *g){return g==gameObject?gameTurn:~0u;}
static void __stdcall dropRef(U *g){if(g!=gameObject)wrong++;}
static U *__cdecl testGame(U *out){*out=(U)gameObject;return out;}
static void __thiscall emptyFile(U *p){*p=0;}
static void __thiscall releaseFile(U *p){if(*p)wrong++;finished++;}
static void __thiscall makeLoad(U *msg,const U *desc,const void *targets){
    if(targets)wrong++;
    created++;
    msg[0]=(U)address(rec.slots[RecFull]-16);msg[4]=0x79;msg[7]=0;
    msg[13]=msg[14]=0;
    msg[17]=*desc?(U)fileBytes:0;
    msg[18]=msg[19]=*desc?(U)(fileBytes+32):0;
}
static void __thiscall dropLoad(U *msg){if(msg[4]!=0x79)wrong++;destroyed++;}
static void __thiscall testSend(U *network,U *msg){
    if(network!=net || msg[4]!=0x79 || msg[13]!=msg[14] || msg[17]!=msg[18] ||
       !watch.consumed || watch.active || !recBusy)wrong++;
    sent++;
}
#define RVA(p) ((U)(p)-(U)exe)
static C5MLCall view;
static void message(C5MLHandler handler,U id,U option){
    U m[20]={0};m[7]=m[12]=id;m[13]=option;
    C5MLCall f={m,0,{(U)room},0};
    if(handler(&f))wrong++;
}
static void beginLoad(U turn,U mode){
    U m[20]={0};
    clockValue=~0u-1000;
    lockTurn=gameTurn=turn;
    signals[0]=2;signals[1]=0;signals[10]=3;
    ((Byte *)signals)[22]=1;
    makeLoad(m,fileDesc,0);
    C5MLCall f={m,0,{(U)room},0};
    if(recLoad(&f))wrong++;
    dropLoad(m);
    lockTurn=~0u;
    if(!watch.active)return;
    message(recReady,1,0);
    message(recBarrier,5,0);
    message(recDone,0,0);
    for(U k=0;k<11;k++)message(recOptions,5,mode==2?0:k);
    message(recReady,0,0);message(recReady,5,0);
    message(recBarrier,1,0);message(recBarrier,0,0);
    if(mode==1){message(recBarrier,5,0);signals[0]=0;signals[1]=2;}
    clockValue+=4500;
    message(recReady,1,0);
    if(recFrame(&view))wrong++;
    clockValue+=500;
}
__declspec(dllexport) int recoveryCases(void){
    exe=(Byte *)world;
    recThread=GetCurrentThreadId();
    room[0]=(U)world;room[8]=(U)roster;roster[9]=3;
    peer[1][4]=111;peer[1][5]=1;peer[5][4]=555;peer[5][5]=5;
    net[0]=(U)room;netPtr=(U)net;appPtr=(U)world;
    world[0x6f0/4]=(U)world;world[0x1460/4]=(U)world;view.self=world;
    gameObject[0]=(U)iface;iface[5]=(U)testTurn;iface[1]=(U)dropRef;
    contextPtr=(U)testGame;fileDesc[0]=1;
    rec.slots[RecFull]=16;rec.session=0;rec.manager=RVA(&netPtr);rec.app=RVA(&appPtr);
    rec.context=RVA(&contextPtr);rec.game=RVA(testGame);rec.lookup=RVA(findConnection);
    rec.counters=RVA(signals);rec.turnLock=RVA(&lockTurn);rec.descriptor=RVA(fileDesc);
    rec.empty=RVA(emptyFile);rec.release=RVA(releaseFile);rec.create=RVA(makeLoad);
    rec.dispose=RVA(dropLoad);rec.send=RVA(testSend);
    beginLoad(10,0);EXPECT(watch.active && !sent && watch.barriers==2);
    EXPECT(!recFrame(&view) && sent==1 && !watch.active);
    beginLoad(10,0);EXPECT(!watch.active && !recFrame(&view) && sent==1);
    beginLoad(11,1);EXPECT(!recFrame(&view) && sent==2);
    beginLoad(12,1);message(recDone,1,0);EXPECT(!recFrame(&view) && !watch.active);
    beginLoad(13,2);EXPECT(!recFrame(&view) && sent==2);
    beginLoad(14,0);peer[1][4]++;EXPECT(!recFrame(&view) && !watch.active);
    beginLoad(15,0);roster[9]--;EXPECT(!recFrame(&view) && !watch.active);roster[9]++;
    beginLoad(16,0);fileBytes[0]++;EXPECT(!recFrame(&view) && !watch.active);
    beginLoad(17,0);gameTurn++;EXPECT(!recFrame(&view) && !watch.active);
    beginLoad(18,0);roster[2]=1;EXPECT(!recFrame(&view) && !watch.active);
    beginLoad(19,0);EXPECT(!watch.active);roster[2]=0;
    beginLoad(20,0);net[74]=1;EXPECT(!recFrame(&view) && !watch.active);net[74]=0;
    beginLoad(21,1);signals[1]=0;EXPECT(!recFrame(&view) && sent==2);
    beginLoad(22,0);signals[6]=1;EXPECT(!recFrame(&view) && !watch.active);signals[6]=0;
    beginLoad(23,0);watch.entered[0]=0;EXPECT(!recFrame(&view) && sent==2);
    beginLoad(24,0);clockValue+=REC_WINDOW;EXPECT(!recFrame(&view) && !watch.active);
    EXPECT(sent==2 && !wrong && destroyed==created && finished==2);
    return 0;
}
