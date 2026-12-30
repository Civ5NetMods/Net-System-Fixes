#pragma once
// A peer left after sending Ready. The smaller quorum started once without
// the last guest. Its late Ready then reset the barrier and shared AI turn
// on the surviving peers. Never change the quorum or replay Ready here.
enum { DropOff, DropFirst, DropSecond, DropSent };
static struct {
    U phase,missing,suffix,at,barriers;
    Byte profile[64],entered[64];
} readyDrop;

static void dropStop(const char *outcome){
    if(readyDrop.phase==DropSent)report(outcome,recTurn);
    readyDrop.phase=DropOff;
}
static void dropBegin(void){
    readyDrop.phase=DropFirst;
    readyDrop.suffix=readyDrop.barriers=0;
    for(U i=0;i<64;i++)readyDrop.profile[i]=readyDrop.entered[i]=0;
}
// Check every original connection, including empty slots. Keep the original
// roster intact for the other recovery paths and for the Flush observer.
static int dropRoster(int first){
    U host,n,missing=64;
    U *session=recHost(&host,&n);
    if(!session || (U)session!=recSession || host!=watch.host || n+1!=watch.n)return 0;
    for(U i=0;i<64;i++){
        if(i==host)continue;
        U token=recConnection(session,i);
        if(token==recTokens[i])continue;
        if(token || missing!=64 || !watch.seen[i])return 0;
        missing=i;
    }
    if(missing==64 || (!first && missing!=readyDrop.missing))return 0;
    readyDrop.missing=missing;
    return 1;
}
// Called before the original Ready handler, while the first barrier still exists.
static int dropLateReady(U last){
    U n=watch.n-1;
    const U *c=wordAt(rec.counters);
    if(last==watch.host || !watch.seen[watch.host] || c[10]!=n ||
       c[0]!=n-1 || c[1] || readyDrop.barriers!=n-1 || !dropRoster(1))return 0;
    for(U i=0;i<64;i++){
        if(i!=watch.host && !recTokens[i])continue;
        if(i==readyDrop.missing){
            if(readyDrop.profile[i] || readyDrop.entered[i])return 0;
        }else if(readyDrop.profile[i]!=WakeProfile || readyDrop.entered[i]!=(i!=last))return 0;
    }
    readyDrop.phase=DropSecond;
    readyDrop.barriers=0;
    for(U i=0;i<64;i++)readyDrop.profile[i]=readyDrop.entered[i]=0;
    return 1;
}
static int dropAccept(U kind,U id,U opt,U now){
    if(readyDrop.phase==DropSent){
        if(kind==RecDone && readyDrop.barriers+1==watch.n){
            dropStop("ready drop barrier completed, turn");
            return 1;
        }
        if(kind!=RecBarrier || id==readyDrop.missing || readyDrop.entered[id])return 0;
        readyDrop.entered[id]=1;
        ++readyDrop.barriers;
        return 1;
    }
    if(kind==RecOption){
        if(readyDrop.phase==DropSecond && id==readyDrop.missing)return 0;
        readyDrop.at=now;
        return wakeOption(&readyDrop.suffix,readyDrop.profile+id,opt);
    }
    if(readyDrop.phase!=DropFirst)return 0;
    if(kind==RecReady && !watch.seen[id]){
        if(watch.ready+1<watch.n)return 1;
        readyDrop.at=now;
        return dropLateReady(id);
    }
    if(kind!=RecBarrier || !watch.seen[id] || readyDrop.entered[id] ||
       readyDrop.profile[id]!=WakeProfile)return 0;
    readyDrop.entered[id]=1;
    ++readyDrop.barriers;
    return 1;
}
static int dropContextValid(C5MLCall *f){
    Byte *app=pointerAt(rec.app);
    const U *c=wordAt(rec.counters);
    const Byte *flags=(const Byte *)c;
    if(!rngEnabled || watch.reported || wake.phase!=WakeOff || orderStage ||
       watch.ready!=watch.n || watch.barriers || c[10]!=watch.n-1 || c[0] || c[1] || c[6] ||
       flags[19] || flags[22] || flags[23] || flags[32] ||
       *wordAt(rec.turnLock)!=~0u || *wordAt(wakePath.aiTurn)!=~0u ||
       *wordAt(rec.flushCount)!=watch.n || !recMemory(app,0x6f4) || field(app,0x6f0)!=f->self ||
       !dropRoster(0) || !rngDispatchValid() || !wakeCurrent())return 0;
    for(U i=0;i<64;i++){
        if(!watch.seen[i] || i==readyDrop.missing)continue;
        if(*wordAt(rngPath.players+i*24+4)!=recTurn)return 0;
    }
    return 1;
}
static void dropFrame(C5MLCall *f,U now){
    if(readyDrop.phase==DropSent){
        if(now-readyDrop.at>WakeTimeout)dropStop("ready drop recovery timed out, turn");
        return;
    }
    if(now-watch.lastReady>WakeTimeout){readyDrop.phase=DropOff;return;}
    if(now-readyDrop.at<REC_WAIT)return;
    if(!dropContextValid(f)){readyDrop.phase=DropOff;return;}
    // A valid prefix can still complete. Each option restarts the quiet
    // interval, but never extends the deadline anchored to the last Ready.
    for(U i=0;i<64;i++)
        if(watch.seen[i] && i!=readyDrop.missing && readyDrop.profile[i]!=WakeProfile)return;
    wakeAttempt=1;wakeTurn=recTurn;wakeSession=recSession;
    readyDrop.phase=DropSent;readyDrop.at=now;
    wakeBusy=1;
    report("ready drop repeating host AI completion, turn",recTurn);
    // Stock sender obtains the active player and turn. Every recipient must
    // independently pass the game's own check of all remaining AI stamps.
    ((void (__cdecl *)(void))address(rngPath.send))();
    wakeBusy=0;
}
