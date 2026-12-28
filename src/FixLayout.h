#pragma once
#include "Civ5Image.h"
typedef struct {unsigned slot,method,queues;} TimerLayout;
typedef struct {
    unsigned FrameSlot,FrameMethod,App,Device,GameView,Network,NetProxy,Clock;
    unsigned LastFrame,TimeLow,TimeHigh,PublicLow,PublicHigh,Playback;
    unsigned Prepare,FirstQueue,DrainFirst,CoreQueue,DrainCore,ViewQueue,DrainView;
    unsigned DrainEvents,UpdateView,queues;
} FrameLayout;
static inline int eventQueue(const CivImage *im,unsigned q,unsigned records){
    return !(q&3) && ciIn(im->data,q,0x1001004) && records==q+0xc80;
}
// Resolve the record producer through the this-adjustor, timer update and
// reserve calls. Type, capacity, stride and calling convention must agree.
static inline int timerLayout(const CivImage *im,TimerLayout *out){
    static const unsigned short update[]={1},reserve[]={1,13,42};
    unsigned found=0;
    for(unsigned m=im->code.start;m<=im->code.end-8;m++){
        if(ciWord(im->bytes+m)!=0xe904e983)continue;
        unsigned fn=ciCall(im,m+3);
        if(!ciShape(im,fn,18,0xd9f6fc20,CIV_MOVES(update)))continue;
        unsigned r=ciCall(im,fn);
        if(!ciShape(im,r,83,0x048bd0d0,CIV_MOVES(reserve)))continue;
        unsigned q=ciAbs(im,r+1),slot=ciSingleSlot(im,m);
        if(!slot || !ciIn(im->ro,ciAbs(im,r+42),4) || !eventQueue(im,q,ciAbs(im,r+13)))continue;
        if(found)return 0;
        found=1;out->queues=q;out->slot=slot;out->method=m;
    }
    return found!=0;
}
static inline unsigned timerCaller(const CivImage *core){
    unsigned found=0;
    // The timer call in the BNW core ends just before the function epilogue.
    for(unsigned p=core->code.start;p<=core->code.end-32;p++){
        if(ciWord(core->bytes+p)!=0x002404c7 || !ciShape(core,p,32,0xa5148b9b,0,0))continue;
        if(found)return 0;
        found=p+19;
    }
    return found;
}
static inline int frameLayout(const CivImage *im,FrameLayout *out){
    // Offsets below are operands inside the verified DX9 frame path.
    static const unsigned short frameMoves[]={
        6,12,19,27,35,41,47,52,63,76,91,149,181,187,193,200,212,217,222,228,234,240,
        254,260,266,274,284,290,302,307,325,344,353,360,367,372,377,402,421,430,
        437,444,449,454,473,482,489,496,501,506,511};
    static const unsigned short viewMoves[]={7,51,82,96,114,124},netMoves[]={1,12,20};
    static const unsigned short devMoves[]={1},prepareMoves[]={1,16},type2Moves[]={26};
    static const unsigned short firstMoves[]={17},coreMoves[]={19};
    unsigned frame=0,view=0,network=0;
    for(unsigned i=im->code.start;i<=im->code.end-4;i++){
        unsigned head=ciWord(im->bytes+i);
        if(head==0x8b575651 && ciShape(im,i,515,0x86557cb3,CIV_MOVES(frameMoves))){
            if(frame)return 0;
            frame=i;
        }
        if(head==0x5368ec83 && ciShape(im,i,140,0x321e1b4a,CIV_MOVES(viewMoves))){
            if(view)return 0;
            view=i;
        }
        if(head==0x042444d9 && i>=im->code.start+5 &&
           ciShape(im,i-5,27,0x4d555b1a,CIV_MOVES(netMoves))){
            if(network)return 0;
            network=i-5;
        }
    }
    if(!frame || !view || !network)return 0;
    unsigned slot=ciSingleSlot(im,frame),viewSlot=ciSingleSlot(im,view);
    if(!slot || viewSlot<12 || !ciIn(im->ro,viewSlot-12,16))return 0;
    unsigned device=ciCall(im,frame+51),record=ciCall(im,frame+306);
    if(!ciShape(im,device,27,0x7d7bacf9,CIV_MOVES(devMoves)) ||
       !ciShape(im,record,81,0x99235146,CIV_MOVES(type2Moves)))return 0;
    out->FrameSlot=slot;out->FrameMethod=frame;
    out->GameView=viewSlot-12;out->UpdateView=view;
    out->App=ciAbs(im,frame+377);out->Network=ciAbs(im,network+12);
    out->Device=ciAbs(im,device+1);out->NetProxy=ciAbs(im,view+124);
    out->Clock=ciAbs(im,view+82);
    out->LastFrame=ciAbs(im,frame+234);out->TimeLow=ciAbs(im,frame+228);
    out->TimeHigh=ciAbs(im,frame+212);out->PublicLow=ciAbs(im,frame+240);
    out->PublicHigh=ciAbs(im,frame+217);out->Playback=ciAbs(im,frame+222);
    out->Prepare=ciCall(im,frame+283);
    out->FirstQueue=ciAbs(im,frame+367);out->DrainFirst=ciCall(im,frame+371);
    out->CoreQueue=ciAbs(im,frame+444);out->DrainCore=ciCall(im,frame+448);
    out->ViewQueue=ciAbs(im,frame+496);out->DrainView=ciCall(im,frame+500);
    out->queues=ciAbs(im,frame+290);out->DrainEvents=ciCall(im,frame+510);
    unsigned globals[]={out->App,out->Device,out->Network,out->NetProxy,out->Clock,
        out->LastFrame,out->TimeLow,out->TimeHigh,out->PublicLow,out->PublicHigh,out->Playback};
    for(unsigned i=0;i<sizeof globals/sizeof globals[0];i++)
        if((globals[i]&3) || !ciIn(im->data,globals[i],4))return 0;
    if(!eventQueue(im,out->queues,ciAbs(im,frame+302)) || out->queues!=ciAbs(im,frame+506) ||
       out->App!=ciAbs(im,view+51) || out->Clock!=ciAbs(im,view+96) ||
       out->TimeLow!=ciAbs(im,frame+187) || out->TimeHigh!=ciAbs(im,frame+200) ||
       out->LastFrame!=ciAbs(im,frame+149) || out->LastFrame!=ciAbs(im,frame+35) ||
       out->TimeLow+4!=out->TimeHigh || out->TimeHigh+4!=out->LastFrame ||
       out->PublicLow+4!=out->PublicHigh || out->PublicLow+16!=out->Playback ||
       out->ViewQueue!=ciAbs(im,frame+473) || out->CoreQueue!=ciAbs(im,frame+421) ||
       !ciIn(im->data,out->FirstQueue,0x104) || !ciIn(im->data,out->CoreQueue,0xd04) ||
       !ciIn(im->data,out->ViewQueue,0x704))return 0;
    return ciShape(im,out->Prepare,30,0x4a44b750,CIV_MOVES(prepareMoves)) &&
        ciAbs(im,out->Prepare+1)==out->Playback &&
        ciShape(im,out->DrainFirst,32,0xf88d55ee,CIV_MOVES(firstMoves)) &&
        ciShape(im,out->DrainCore,32,0x579a13b0,CIV_MOVES(coreMoves)) &&
        ciShape(im,out->DrainView,32,0x222109f5,CIV_MOVES(firstMoves)) &&
        ciShape(im,out->DrainEvents,34,0xfe14908f,CIV_MOVES(firstMoves));
}

// Only the pre-ready part of a host reload needs a network-only update.
// Check the GameView call through NetProxy before the view-ready branch,
// and follow the unique store of the constructed clock into the same global.
typedef struct {unsigned clockTable,tick;} LoadingLayout;
static inline int loadingLayout(const CivImage *im,const FrameLayout *frame,unsigned proxySlot,LoadingLayout *out){
    static const unsigned short tail[]={4,17},store[]={7,12,17},ctor[]={5};
    unsigned end=frame->UpdateView+140;
    if(proxySlot<0x74 || !ciIn(im->ro,proxySlot-0x74,0x78) ||
       !ciShape(im,end,21,0xd56c0289,CIV_MOVES(tail)) ||
       !ciShape(im,ciCall(im,end+3),1,0x460b3072,0,0) ||
       !ciIn(im->code,end+21+ciWord(im->bytes+end+17),1))return 0;
    unsigned table=0;
    for(unsigned p=im->code.start;p+30<=im->code.end;p++){
        if(im->bytes[p]!=0x85 || ciAbs(im,p+17)!=frame->Clock ||
           !ciShape(im,p,30,0xcc723860,CIV_MOVES(store)))continue;
        unsigned init=ciCall(im,p+6);
        if(table || !ciIn(im->code,init,88) ||
           !ciShape(im,init+66,22,0x1154960c,CIV_MOVES(ctor)))return 0;
        table=ciAbs(im,init+71);
        if((table&3) || !ciIn(im->ro,table,24))return 0;
    }
    if(!table)return 0;
    unsigned tick=ciAbs(im,table+8);
    if(!ciShape(im,tick,141,0x53cf256b,0,0) || !ciIn(im->code,ciAbs(im,table+20),1))return 0;
    *out=(LoadingLayout){table,tick};
    return 1;
}

// Multiplayer staging lives in the front end. Resolve its two foreground
// updates independently so a UI change cannot disable the in-match path.
typedef struct {unsigned Menu,UpdateMenu,UI,UpdateUI;} LobbyLayout;
static inline int lobbyLayout(const CivImage *im,const FrameLayout *frame,LobbyLayout *out){
    static const unsigned short calls[]={37,45},uiMoves[]={12};
    static const unsigned short menuMoves[]={2,15,21,41,51,64,72},drawMoves[]={2,7};
    unsigned tail=frame->FrameMethod+515;
    if(!ciShape(im,tail,49,0x2f3593d6u,CIV_MOVES(calls)))return 0;
    unsigned ui=ciAbs(im,tail+37),update=ciCall(im,tail+44);
    if((ui&3) || !ciIn(im->data,ui,4) ||
       !ciShape(im,update,20,0x63dbec83u,CIV_MOVES(uiMoves)) ||
       ciAbs(im,update+12)!=frame->App ||
       !ciShape(im,update+187,142,0xaa5fb4d7u,0,0) ||
       !ciShape(im,update+469,37,0xc078c547u,0,0))return 0;

    unsigned menu=0;
    for(unsigned p=im->code.start;p<=im->code.end-82;p++){
        if(im->bytes[p]!=0x8b || im->bytes[p+1]!=0x0d || ciAbs(im,p+2)!=frame->Clock ||
           !ciShape(im,p,82,0x139ca08du,CIV_MOVES(menuMoves)))continue;
        if(menu || ciAbs(im,p+15)!=frame->NetProxy || ciAbs(im,p+21)!=frame->Clock ||
           ciAbs(im,p+41)!=ciAbs(im,p+64) || !ciIn(im->data,ciAbs(im,p+41),4) ||
           !ciIn(im->ro,ciAbs(im,p+51),4) || !ciIn(im->code,ciCall(im,p+71),1))return 0;
        menu=p;
    }
    if(!menu)return 0;
    unsigned slot=ciSingleSlot(im,menu);
    if(slot<12 || !ciIn(im->ro,slot-12,20))return 0;
    // The adjacent draw method must reference the same UI. Never invoke it.
    unsigned draw=ciAbs(im,slot+4);
    if(!ciShape(im,draw,11,0x026cd2c4u,CIV_MOVES(drawMoves)) ||
       ciAbs(im,draw+2)!=ui || !ciIn(im->code,ciCall(im,draw+6),1))return 0;
    *out=(LobbyLayout){slot-12,menu,ui,update};
    return 1;
}
