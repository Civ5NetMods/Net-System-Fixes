#pragma once
#include "TurnLayout.h"

// Observe a guest cancelling just before the host ends its turn. The host
// must see its own broadcast return and all but one real final confirmation.
enum { CancelWindow=250, StepGap=1000, StableSteps=5000, NoSeat=64 };
typedef struct {
    U session,host,n,turn,tokens[64],cancelAt[64],lastCancel;
    Byte cancelled[64],final[64];
    U original[13],subject,confirmed,finals,waiting,checked;
    U tracking,first,last,seq,due;
} TurnRetry;
static TurnLayout turnPath;
static TurnRetry retry;
static U turnEnabled,attemptSession,attemptTurn;

static void turnStop(void){retry.session=0;}
static int turnRoster(U *room,int start){
    U count=1;
    for(U i=0;i<64;i++)if(i!=retry.host){
        U token=recConnection(room,i);
        if(start)retry.tokens[i]=token;
        else if(token!=retry.tokens[i])return 0;
        if(token)count++;
    }
    return count==retry.n;
}
static int turnContext(int start){
    U host,n,turn,*room=recHost(&host,&n);
    if(!room || watch.active || n<3 || wakeBusy || pollDepth ||
       !hostGameTurn(host,&turn) || turn>=0x7fffffffu ||
       (attemptSession==(U)room && attemptTurn==turn))return 0;
    if(start){
        retry.session=(U)room;retry.host=host;retry.n=n;retry.turn=turn;
        retry.subject=retry.waiting=NoSeat;
        retry.confirmed=retry.finals=retry.tracking=retry.due=0;
        for(U i=0;i<64;i++)retry.cancelled[i]=retry.final[i]=retry.tokens[i]=0;
    }
    return retry.session==(U)room && retry.host==host && retry.turn==turn &&
           retry.n==n && turnRoster(room,start);
}
static int turnMember(U id){return id<64 && (id==retry.host || retry.tokens[id]);}

static int turnMessage(C5MLCall *f){
    if(!turnEnabled || GetCurrentThreadId()!=recThread)return 0;
    const U *m=f->self;
    if(((U)m&3) || !recMemory(m,52)){turnStop();return 0;}
    U id=m[12],from=m[7],now=tickMs();
    if(m[0]==(U)address(turnPath.table[TurnCancel])){
        // A later cancellation invalidates the entire original decision.
        if((retry.session && retry.subject!=NoSeat) || m[4]!=0x88 || from!=id ||
           !turnContext(!retry.session || now-retry.lastCancel>CancelWindow) ||
           retry.session!=f->args[0] || !turnMember(id) || id==retry.host){
            turnStop();return 0;
        }
        retry.cancelled[id]=1;
        retry.cancelAt[id]=retry.lastCancel=retry.checked=now;
        return 0;
    }
    if(!retry.session)return 0;
    if(retry.session!=f->args[0] || !turnMember(id)){turnStop();return 0;}
    if(m[0]==(U)address(turnPath.table[TurnReady]) && m[4]==0x22){
        if(from==id)retry.cancelled[id]=0;
        if(from!=retry.host && from!=id){turnStop();return 0;}
        if(id==retry.subject){
            if(from!=retry.host || retry.confirmed)turnStop();
            else retry.confirmed=1;
        }
        return 0;
    }
    if(m[0]!=(U)address(turnPath.table[TurnFinal]) || m[4]!=0x87 || from!=id ||
       retry.subject==NoSeat){turnStop();return 0;}
    if(retry.final[id])return 0;
    retry.final[id]=1;
    if(++retry.finals==retry.n){turnStop();return 0;}
    if(retry.finals==retry.n-1){
        if(!retry.confirmed || !retry.final[retry.host] || !retry.final[retry.subject]){
            turnStop();return 0;
        }
        for(U i=0;i<64;i++)if(turnMember(i) && !retry.final[i])retry.waiting=i;
    }
    return 0;
}
static int turnBroadcast(C5MLCall *f){
    if(!turnEnabled || GetCurrentThreadId()!=recThread || !retry.session)return 0;
    const U *m=(const U *)f->args[0];
    if(((U)m&3) || !recMemory(m,52) || m[0]!=(U)address(turnPath.table[TurnReady]))return 0;
    U id=m[12],now=tickMs();
    if(!turnMember(id) || (U)f->self!=retry.session){turnStop();return 0;}
    if(!retry.cancelled[id] || now-retry.cancelAt[id]>CancelWindow)return 0;
    if(retry.subject!=NoSeat || f->caller!=address(turnPath.broadcastReturn) ||
       f->args[1]!=1 || m[4]!=0x22 || ((const Byte *)m)[4]!=1 || !turnContext(0)){
        turnStop();return 0;
    }
    // This stock message has only a scalar header and one seat. Keep a value
    // copy before transport assigns delivery IDs. Never retain the call object
    // or invoke the end-turn constructor again (it can change local state).
    for(U i=0;i<13;i++)retry.original[i]=m[i];
    retry.subject=id;
    return 0;
}
static void turnSlice(C5MLCall *f){
    if(!retry.session || retry.waiting==NoSeat)return;
    const U *m=f->self;
    if(f->args[0]!=retry.session || ((U)m&3) || !recMemory(m,52) ||
       m[0]!=(U)address(orderPath.table) || m[4]!=0x73){turnStop();return;}
    if(m[7]!=retry.waiting)return;
    U now=tickMs(),seq=m[12];
    if(retry.tracking && seq<=retry.seq)return;
    if(!retry.tracking || now-retry.last>StepGap || seq!=retry.seq+1){
        retry.tracking=1;
        retry.first=now;
    }
    retry.seq=seq;retry.last=now;retry.due=now-retry.first>=StableSteps;
}
static int turnMarks(void){
    // Re-read the game's accepted state after the handlers have returned.
    for(U i=0;i<64;i++)if(turnMember(i)){
        U row=rngPath.players+i*24;
        // The native final getter compares the turn stamp. The byte at
        // +16 alone can belong to the previous turn.
        if(address(row)[15]!=1 || (*wordAt(row+20)==retry.turn)!=retry.final[i])return 0;
    }
    return 1;
}
static void turnFrame(C5MLCall *f){
    typedef U (__thiscall *Local)(void *);
    typedef void (__thiscall *Notify)(void *,void *,U);
    U now=tickMs();
    if(retry.subject==NoSeat && now-retry.lastCancel>CancelWindow){turnStop();return;}
    if(retry.tracking && now-retry.last>StepGap)retry.due=0;
    if(!retry.due && now-retry.checked<250)return;
    retry.checked=now;
    Byte *app=pointerAt(rec.app);
    if(!turnEnabled || !recMemory(app,0x6f4) || field(app,0x6f0)!=f->self ||
       !turnContext(0)){turnStop();return;}
    if(!retry.due)return;
    U *manager=(U *)pointerAt(rec.manager);
    if(!turnMarks() || !wakeDispatchValid(&wakePath) ||
       !wakeMethodValid(rec.session+0x4c,rngPath.broadcast) ||
       ((Local)address(wakePath.current))(manager)!=retry.host){turnStop();return;}
    U seat=retry.waiting,m[13];
    for(U i=0;i<13;i++)m[i]=retry.original[i];
    attemptSession=retry.session;attemptTurn=retry.turn;
    turnStop();
    wakeBusy=1;
    ((Notify)address(wakePath.notify))(manager,m,seat);
    wakeBusy=0;
    report("retried timer readiness, turn",attemptTurn);
}
