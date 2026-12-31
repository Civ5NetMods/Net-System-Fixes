#pragma once
#include "RecoveryLayout.h"
#include "Recovery.h"
#include "WakeLayout.h"
#include "FlushLayout.h"
#include "RngLayout.h"
#include "Wake.h"
WIN U __stdcall GetCurrentThreadId(void);
static RecoveryLayout rec;
static Recovery watch;
static Wake wake;
static WakeLayout wakePath;
static RngLayout rngPath;
static U rngEnabled;
static U wakeEnabled,wakeBusy,wakeAttempt,wakeTurn,wakeSession;
static U recThread,recTurn,recSession,recProbe,recTokens[64];
static int recEnabled;
static int recMemory(const void *p,U n);
static U *recHost(U *host,U *n);
static void turnSlice(C5MLCall *f);
#include "OrderedWake.h"
static int recMemory(const void *p,U n){
    U a=(U)p;
    CivPage m;
    if(a<65536 || a+n<a || VirtualQuery(p,&m,sizeof m)!=sizeof m ||
       m.state!=0x1000 || (m.protect&0x100) || !(m.protect&0xee))return 0;
    U delta=a-(U)m.base;
    return delta<m.size && n<=m.size-delta;
}
static U *recHost(U *host,U *n){
    U *net=(U *)pointerAt(rec.manager);
    if(!recMemory(net,0x130) || net[74]!=net[75])return 0;
    U *session=(U *)net[0];
    if(!recMemory(session,0x84) || session[0]!=(U)address(rec.session) ||
       ((Byte *)session)[0x45])return 0;
    U *players=(U *)session[8];
    if(!recMemory(players,40) || players[1]>=64 || players[1]!=players[2] ||
       players[9]<2 || players[9]>64)return 0;
    *host=players[1];*n=players[9];
    return session;
}
static U recConnection(U *session,U seat){
    typedef U *(__thiscall *Lookup)(U *,U);
    U *p=((Lookup)address(rec.lookup))(session,seat);
    return recMemory(p,24) && p[5]==seat?p[4]:0;
}
static int recRoster(U *session,U host,U n,int start){
    if(!start && ((U)session!=recSession || host!=watch.host || n!=watch.n))return 0;
    U present=1;
    for(U i=0;i<64;i++){
        if(i==host)continue;
        U connection=recConnection(session,i);
        if(start)recTokens[i]=connection;
        else if(recTokens[i]!=connection || (connection!=0)!=watch.seen[i])return 0;
        if(connection)++present;
    }
    return present==n;
}
#include "FlushGuard.h"
static int rngDispatchValid(void);
static int wakeCurrent(void);
#include "ReadyDrop.h"
// Only report the outcome of an actual attempt. A normal resync stays silent.
static void wakeStop(const char *outcome){
    releaseSlice();
    if(wake.phase>=WakeLocal)report(outcome,recTurn);
    wake.phase=WakeOff;
}
#include "WakeHost.h"
#include "TurnRetry.h"
#include "JoinGuard.h"
// Only arm from the full local loopback of an ordinary host reload.
static int recLoad(C5MLCall *f){
    if(GetCurrentThreadId()!=recThread || !recMemory(f->self,80))return 0;
    turnStop();
    const U *msg=f->self;
    // The host can receive its own empty ForceResync behind the full save and
    // FlushMessage. LoadGameState ignores it. Keep the pending observers, but
    // never arm from an empty message or extend an in-flight recovery.
    if(msg[17]==msg[18] && watch.active && !watch.ready && wake.phase==WakeWatch &&
       f->args[0]==recSession && msg[7]==watch.host && msg[13]==msg[14] &&
       msg[0]==(U)address(rec.slots[RecFull]-16) && msg[4]==0x79)return 0;
    dropStop("ready drop cancelled by resync, turn");
    wakeStop("recovery cancelled by resync, turn");
    if(msg[17]==msg[18])return 0;
    joinWindow.room=0;
    flushGuard=(FlushGuard){0};
    sliceClear();
    watch.active=0;
    if(msg[0]!=(U)address(rec.slots[RecFull]-16) || msg[4]!=0x79 || msg[13]!=msg[14] ||
       !msg[17] || msg[18]<msg[17] || msg[19]<msg[18])return 0;
    U host,n;
    U *session=recHost(&host,&n);
    if(!session || f->args[0]!=(U)session || msg[7]!=host)return 0;
    U turn=*wordAt(rec.turnLock);
    if(turn>=0x7fffffffu || !recRoster(session,host,n,1))return 0;
    recTurn=turn;recSession=(U)session;
    recProbe=tickMs();recStart(&watch,n,host,recProbe);
    joinBegin(session);
    if((wakeEnabled || rngEnabled) && !wakeBusy && n>=3 &&
       (!wakeAttempt || wakeTurn!=turn || wakeSession!=recSession)){
        wakeBegin(&wake,recProbe);
        if(rngEnabled && n>=4)dropBegin();
    }
    return 0;
}
static int recMessage(C5MLCall *f,U kind){
    if(GetCurrentThreadId()!=recThread)return 0;
    if(kind!=RecOption)turnStop();
    if(!watch.active || f->args[0]!=recSession)return 0;
    const U *msg=f->self;
    if(!recMemory(msg,kind==RecOption?56:kind==RecReady?52:32)){
        dropStop("ready drop interrupted, turn");
        wakeStop("recovery interrupted, turn");return 0;
    }
    U id=msg[7];
    if(id>=64 || (id!=watch.host && !recTokens[id]) ||
       ((kind==RecReady || kind==RecOption) && msg[12]!=id)){
        dropStop("ready drop interrupted, turn");
        wakeStop("recovery interrupted, turn");return 0;
    }
    U now=tickMs();
    if(readyDrop.phase && !dropAccept(kind,id,kind==RecOption?msg[13]:0,now))
        dropStop("ready drop interrupted, turn");
    if(!wakeAccept(&wake,&watch,kind,id,kind==RecOption?msg[13]:0,now)){
        wakeStop(wake.phase==WakeFollow && kind==RecDone ?
                 "recovery barrier completed, turn" : "recovery interrupted, turn");
    }
    recObserve(&watch,kind,id,kind==RecOption?msg[13]:0,now);
    if(!watch.active || watch.ready>=watch.n)joinWindow.room=0;
    return 0;
}
static int recOptions(C5MLCall *f){return recMessage(f,RecOption);}
static int recReady(C5MLCall *f){return recMessage(f,RecReady);}
static int recBarrier(C5MLCall *f){return recMessage(f,RecBarrier);}
static int recDone(C5MLCall *f){return recMessage(f,RecDone);}

static int recExpired(U now){
    return now-watch.started>600000 || (watch.ready==watch.n && now-watch.lastReady>REC_WINDOW);
}
// The menu can ask after in-game frames have stopped. Never mutate state
// here, and never permit unloading from inside a send or network poll.
static int recoveryCanToggle(void){
    if(wakeBusy || pollDepth)return 0;
    U now=tickMs();
    if(!watch.active || recExpired(now))return 1;
    if(orderStage && now-orderAt<SliceBudget)return 0;
    if(readyDrop.phase==DropSent)
        return readyDrop.barriers+1==watch.n || now-readyDrop.at>WakeTimeout;
    return wake.phase<WakeLocal || wake.phase==WakeFollow || now-wake.at>WakeTimeout;
}
static int recFrame(C5MLCall *f){
    if(GetCurrentThreadId()!=recThread || wakeBusy)return 0;
    if(retry.session)turnFrame(f);
    if(!watch.active)return 0;
    U now=tickMs();
    if(now-recProbe<(orderStage==SlicePrepare?16u:100u))return 0;
    recProbe=now;
    if(recExpired(now)){
        dropStop("ready drop recovery timed out, turn");
        wakeStop("recovery timed out, turn");
        watch.active=0;return 0;
    }
    if(watch.ready!=watch.n)return 0;
    if(readyDrop.phase>=DropSecond){
        dropFrame(f,now);
        return 0;
    }
    // The start deadline never shortens a retry already in flight.
    if(now-watch.lastReady>WakeTimeout && wake.phase<=WakeWatch){
        if(wake.phase==WakeWatch)wakeStop("recovery timed out, turn");
        return 0;
    }
    if(watch.reported){
        if(wake.phase!=WakeOff)wakeFrame(f,now);
        return 0;
    }
    const U *c=wordAt(rec.counters);
    if(watch.entered[watch.host] && (!((const Byte *)c)[22] || c[6])){
        watch.active=0;return 0;
    }
    U reason=recCandidate(&watch,now,c[0],c[1]);
    if(!reason)return 0;
    U host,n;
    U *session=recHost(&host,&n);
    Byte *app=pointerAt(rec.app);
    if(!session || !recRoster(session,host,n,0) || c[10]!=n || *wordAt(rec.turnLock)!=~0u ||
       !recMemory(app,0x6f4) || field(app,0x6f0)!=f->self){
        watch.active=0;return 0;
    }
    // A partial comparison can still make progress. Commit to one missing
    // guest only after the count reaches n-1, then start the stability timer.
    if(reason==REC_RNG && c[1]<n-1)return 0;
    watch.reported=reason;
    if(reason==REC_RNG && rngEnabled && wake.phase==WakeWatch){
        wake.at=now;
        wake.rngSlot=rngMissing();
        if(wake.rngSlot>=64 || c[1]!=n-1)wake.phase=WakeOff;
    }
    return 0;
}
