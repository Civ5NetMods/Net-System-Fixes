#pragma once
#include "OrderLayout.h"
// Host-thread projection of the next native counter position. Never exported.
typedef struct {
    U thread,session,counter,host,n,step,pos,last,clean;
    U members[2],seen[2];
    U started,mode,ack;
} SliceState;
enum { SlicePrepare=1, SliceRestart=2, SliceBudget=1000 };
static OrderLayout orderPath;
static SliceState traceSlice;
static U orderEnabled,pollDepth;
static void sliceClear(void){traceSlice=(SliceState){0};}
static void sliceSignal(U session,U thread,U host,U n,U step,U pos,U slot,U seq,U now){
    SliceState *s=&traceSlice;
    // Keep the accepted lease through the local Ready. A late reception
    // must not open the send path before the group has been notified.
    if(s->mode==SliceRestart && s->session==session && s->thread==thread &&
       s->host==host && s->n==n)return;
    if(thread!=recThread || n<3 || n>64 || host>=64 ||
       slot>=64 || step!=seq || step>=0x7fffffffu || pos>=n){
        sliceClear();return;
    }
    if(!s->thread || s->thread!=thread || s->session!=session || s->host!=host ||
       s->n!=n || s->step!=step || s->pos!=pos){
        sliceClear();
        if(pos)return;
        s->thread=thread;s->session=session;s->counter=(U)address(orderPath.count);
        s->host=host;s->n=n;s->step=step;
    }
    U mask=1u<<(slot&31),i=slot>>5;
    if((s->seen[i]&mask) || (s->clean && !(s->members[i]&mask))){
        sliceClear();return;
    }
    s->seen[i]|=mask;s->last=now;
    if(++s->pos==n){
        if(!(s->seen[host>>5]&(1u<<(host&31)))){sliceClear();return;}
        s->members[0]=s->seen[0];s->members[1]=s->seen[1];
        s->seen[0]=s->seen[1]=s->pos=0;
        ++s->step;
        if(s->clean<5)++s->clean;
    }
}

// Called after normal filters. A consumed late signal never reaches this point.
static int orderSignal(C5MLCall *f){
    if(!orderEnabled || GetCurrentThreadId()!=recThread)return 0;
    turnSlice(f);
    if(!watch.active)return 0;
    U host,n,*session=recHost(&host,&n);
    const U *m=f->self,*count=wordAt(orderPath.count);
    // A veto forbids consuming the call. Track a forwarded signal during
    // preparation, but require a new successful frame before committing.
    if(!((C5MLCooperative *)f)->available){
        if(traceSlice.mode!=SlicePrepare){sliceClear();return 0;}
        traceSlice.ack=0;
    }
    if(!session || (U)session!=recSession ||
       host!=watch.host || n!=watch.n || f->args[0]!=recSession ||
       ((U)m&3) || !recMemory(m,52) || m[0]!=(U)address(orderPath.table) || m[4]!=0x73){
        sliceClear();return 0;
    }
    sliceSignal(recSession,recThread,host,n,count[-1],*count,m[7],m[12],tickMs());
    return 0;
}
// The validated frame is CheckReady() followed by Update(dt). Run only
// Update during the bounded pause. Nested signals still traverse the loader.
typedef void (__thiscall *PollNetwork)(void *,U);
static int orderFrame(C5MLCall *f){
    if(!orderEnabled || GetCurrentThreadId()!=recThread)return 0;
    if(pollDepth)return 1;
    SliceState *s=&traceSlice;
    if(!s->mode)return 0;
    U host,n,*session=recHost(&host,&n);
    U *count=wordAt(orderPath.count);
    int before=count[-1]==s->step && *count==s->pos && ((Byte *)count)[5]==1;
    int restarted=s->mode==SliceRestart && !count[-1] && *count<s->n && !((Byte *)count)[4];
    if(!watch.active || !session || (U)session!=s->session ||
       s->session!=recSession || host!=s->host || n!=s->n || s->thread!=recThread ||
       s->clean!=5 || s->mode>SliceRestart || tickMs()-s->started>=SliceBudget ||
       (!before && !restarted)){
        sliceClear();return 0;
    }
    if(!((C5MLCooperative *)f)->available){
        // The next frame gets a fresh vote. Never renew the original deadline.
        if(s->mode==SlicePrepare)s->ack=0;
        else sliceClear();
        return 0;
    }
    s->ack=1;
    pollDepth=1;
    ((PollNetwork)address(orderPath.poll))(pointerAt(rec.manager),f->args[0]);
    pollDepth=0;
    return 1;
}
