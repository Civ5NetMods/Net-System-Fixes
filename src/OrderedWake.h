#pragma once
#include "OrderedSlice.h"

// Optional, host-local cooperation with the sole NetTurnSlice subscriber.
// Borrow a data export only while holding its module. Never load a provider.
#ifndef NSF_TEST_CLOCK
WIN int __stdcall GetModuleHandleExW(U,const W *,void **);
WIN void *__stdcall GetProcAddress(void *,const char *);
WIN int __stdcall FreeLibrary(void *);
static OrderedSliceV1 *openSlice(void **lease){
    *lease=0;
    if(!GetModuleHandleExW(0,L"Civ5TurnAcceleration.dll",lease))return 0;
    OrderedSliceV1 *s=GetProcAddress(*lease,"Civ5OrderedSliceV1");
    CivPage page;
    if(!s || ((U)s&3) || VirtualQuery(s,&page,sizeof page)!=sizeof page ||
       page.allocation!=*lease || page.type!=0x1000000 ||
       (page.protect!=4 && page.protect!=8) || !recMemory(s,sizeof *s) ||
       s->size!=sizeof *s)return 0;
    return s;
}
static void closeSlice(void *lease){if(lease)FreeLibrary(lease);}
#else
static OrderedSliceV1 *testSlice;
static OrderedSliceV1 *openSlice(void **lease){*lease=0;return testSlice;}
static void closeSlice(void *lease){(void)lease;}
#endif
static U orderWanted,orderTicket,orderAt,orderStage,orderSerial;
static int sameSlice(const OrderedSliceV1 *s){
    return s && s->size==sizeof *s && s->thread==recThread && s->host==watch.host &&
           s->n==watch.n && s->session==recSession && s->counter==(U)(wordAt(rec.counters)+3);
}
static void releaseSlice(void){
    if(!orderStage)return;
    void *lease;
    OrderedSliceV1 *s=openSlice(&lease);
    if(sameSlice(s) && s->ticket==orderTicket && s->started==orderAt)s->mode=0;
    closeSlice(lease);
    orderStage=0;
}
static int groupValid(const OrderedSliceV1 *s,const U *c){
    if(!sameSlice(s) || s->clean!=5 || s->step!=c[2] || s->pos!=c[3] ||
       s->pos>=s->n || ((const Byte *)c)[17]!=1 || ((const Byte *)c)[16]>1)return 0;
    U members[2]={0};
    for(U i=0;i<64;i++)if(watch.seen[i])members[i>>5]|=1u<<(i&31);
    return members[0]==s->members[0] && members[1]==s->members[1];
}
enum {OrderWait,OrderReady,OrderFallback};
static U orderCheck(OrderedSliceV1 *s,U now){
    const U *c=wordAt(rec.counters);
    if(!groupValid(s,c))return OrderFallback;
    if(!orderStage){
        if(s->mode || now-s->last>500)return OrderFallback;
        if(!++orderSerial)++orderSerial;
        s->ticket=orderTicket=orderSerial;
        s->ack=0;
        s->started=orderAt=now;
        s->mode=orderStage=SlicePrepare;
        return OrderWait;
    }
    if(s->mode!=SlicePrepare || s->ticket!=orderTicket || s->started!=orderAt ||
       now-orderAt>=SliceBudget)return OrderFallback;
    U i=watch.host>>5,mask=1u<<(watch.host&31);
    if(s->ack!=orderTicket || now-s->last<125 || ((const Byte *)c)[16] ||
       s->pos+1!=s->n || s->seen[i]!=(s->members[i]&~mask) ||
       s->seen[1-i]!=s->members[1-i])return OrderWait;
    s->started=orderAt=now;
    s->mode=orderStage=SliceRestart;
    return OrderReady;
}
static int orderWait(U now){
    if(!orderWanted)return 0;
    void *lease;
    OrderedSliceV1 *s=openSlice(&lease);
    U start=orderStage,elapsed=now-orderAt,result=orderCheck(s,now);
    closeSlice(lease);
    if(result==OrderFallback){
        releaseSlice();
        report("wake order fallback, reason (1 unavailable 2 changed 3 timeout)",
               !start?1:elapsed>=SliceBudget?3:2);
    }else if(result==OrderReady){
        report("wake order drained, ms",elapsed);
        report("wake order guest step",wordAt(rec.counters)[2]);
    }else if(!start)report("wake order preparing, turn",recTurn);
    return result==OrderWait;
}
static void orderSent(U now){
    if(!orderStage)return;
    void *lease;
    OrderedSliceV1 *s=openSlice(&lease);
    const U *c=wordAt(rec.counters);
    int ok=sameSlice(s) && s->mode==SliceRestart && s->ticket==orderTicket &&
           s->started==orderAt && s->ack==orderTicket && now-orderAt<SliceBudget &&
           !c[2] && !c[3] && !((Byte *)c)[16];
    closeSlice(lease);
    releaseSlice();
    report("wake order ready before zero",ok);
}
