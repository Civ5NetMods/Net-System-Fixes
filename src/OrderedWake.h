#pragma once
#include "OrderedPoll.h"
static U orderWanted,orderAt,orderStage;
static int sameSlice(const SliceState *s){
    return s->thread==recThread && s->host==watch.host &&
           s->n==watch.n && s->session==recSession && s->counter==(U)(wordAt(rec.counters)+3);
}
static void releaseSlice(void){
    if(!orderStage)return;
    SliceState *s=&traceSlice;
    s->mode=s->ack=0;
    orderStage=0;
}
static int groupValid(const SliceState *s,const U *c){
    if(!sameSlice(s) || s->clean!=5 || s->step!=c[2] || s->pos!=c[3] ||
       s->pos>=s->n || ((const Byte *)c)[17]!=1 || ((const Byte *)c)[16]>1)return 0;
    U members[2]={0};
    for(U i=0;i<64;i++)if(watch.seen[i])members[i>>5]|=1u<<(i&31);
    return members[0]==s->members[0] && members[1]==s->members[1];
}
enum {OrderWait,OrderReady,OrderFallback};
static U orderCheck(SliceState *s,U now){
    const U *c=wordAt(rec.counters);
    if(!groupValid(s,c))return OrderFallback;
    if(!orderStage){
        if(s->mode || now-s->last>500)return OrderFallback;
        s->ack=0;
        s->started=orderAt=now;
        s->mode=orderStage=SlicePrepare;
        return OrderWait;
    }
    if(s->mode!=SlicePrepare || s->started!=orderAt ||
       now-orderAt>=SliceBudget)return OrderFallback;
    U i=watch.host>>5,mask=1u<<(watch.host&31);
    if(!s->ack || now-s->last<125 || ((const Byte *)c)[16] ||
       s->pos+1!=s->n || s->seen[i]!=(s->members[i]&~mask) ||
       s->seen[1-i]!=s->members[1-i])return OrderWait;
    s->started=orderAt=now;
    s->mode=orderStage=SliceRestart;
    return OrderReady;
}
static int orderWait(U now){
    if(!orderWanted || !orderEnabled)return 0;
    SliceState *s=&traceSlice;
    U start=orderStage,elapsed=now-orderAt,result=orderCheck(s,now);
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
    SliceState *s=&traceSlice;
    const U *c=wordAt(rec.counters);
    int ok=sameSlice(s) && s->mode==SliceRestart &&
           s->started==orderAt && s->ack && now-orderAt<SliceBudget &&
           !c[2] && !c[3] && !((Byte *)c)[16];
    releaseSlice();
    report("wake order ready before zero",ok);
}
