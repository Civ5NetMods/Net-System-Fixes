#pragma once

static int wakeMethodValid(U slot,U original){
    Byte *fn=pointerAt(slot);
    if(fn==address(original))return 1;
    // A loader bridge may have been attached since binding the observer.
    CivPage m;
    return fn && VirtualQuery(fn,&m,sizeof m)==sizeof m && m.state==0x1000 &&
           m.type==0x1000000 && (m.protect&0xf0) && !(m.protect&0x100) &&
           m.allocation && m.allocation==GetModuleHandleW(L"C5MLCatalog.dll");
}
static int wakeDispatchValid(const WakeLayout *path){
    return wakeMethodValid(rec.session+0x44,path->direct);
}
static int rngDispatchValid(void){
    return wakeMethodValid(rngPath.handler,rngPath.ack) &&
           wakeMethodValid(rec.session+0x4c,rngPath.broadcast);
}

// A retry is always the authenticated local player's own readiness. The game
// constructs, dispatches and processes it. No client acknowledgements are made
// locally and no incoming event is filtered.
static int wakeOwnReady(U *session,U seat){
    typedef U (__thiscall *Local)(void *);
    typedef U *(__thiscall *Ready)(void *,U);
    typedef void (__thiscall *Notify)(void *,void *,U);
    typedef U *(__thiscall *Lookup)(U *,U);
    U *net=(U *)pointerAt(rec.manager);
    if(seat>=64 || wake.sent[seat] || !watch.seen[seat] || !wakeDispatchValid(&wakePath) ||
       !recMemory(net,0x130) || net[0]!=(U)session || session[0]!=(U)address(rec.session))return 0;
    U local=((Local)address(wakePath.current))(net);
    if(local!=watch.host || (seat!=local && (!recTokens[seat] ||
       recConnection(session,seat)!=recTokens[seat])))return 0;
    U *connection=((Lookup)address(rec.lookup))(session,seat);
    if(!recMemory(connection,24) || connection[5]!=seat)return 0;
    U m[13]={0};
    if(((Ready)address(wakePath.create))(m,local)!=m ||
       m[0]!=(U)address(rec.slots[RecReady]-16) || m[4]!=0x72 || m[12]!=local ||
       !((Byte *)m)[4])return 0;
    wake.sent[seat]=1;
    ((Notify)address(wakePath.notify))(net,m,seat);
    return watch.active && wake.phase!=WakeOff;
}
// Ready clears the shared counts, but the individual turn stamps and
// receipt bits survive until the normal completion of the comparison.
static U rngMissing(void){
    U missing=64;
    if(address(rec.counters)[32])return 64;
    for(U i=0;i<64;i++){
        if(!watch.seen[i])continue;
        U row=rngPath.players+i*24;
        Byte received=address(row)[14];
        if(*wordAt(row+4)!=recTurn || received>1)return 64;
        if(!received){
            if(missing<64 || i==watch.host)return 64;
            missing=i;
        }
    }
    return missing;
}
static int rngExecutable(U p){
    CivPage m;
    return p>=65536 && VirtualQuery((void *)p,&m,sizeof m)==sizeof m &&
           m.state==0x1000 && m.type==0x1000000 && !(m.protect&0x100) && (m.protect&0xf0);
}
static int rngCurrent(void){
    typedef U *(__cdecl *GameRef)(U *);
    typedef U (__stdcall *Getter)(U *);
    typedef void (__stdcall *Release)(U *);
    if(!rngExecutable(*wordAt(rngPath.context)))return 0;
    U *game=0;
    ((GameRef)address(rngPath.game))((U *)&game);
    U *v=recMemory(game,4)?(U *)game[0]:0;
    if(!recMemory(v,24) || !rngExecutable(v[1]))return 0;
    int ok=rngExecutable(v[3]) && rngExecutable(v[5]) &&
           ((Getter)v[3])(game)==watch.host && ((Getter)v[5])(game)==recTurn;
    ((Release)v[1])(game);
    return ok;
}
static U *wakeContext(C5MLCall *f,int initial){
    U host,n;
    U *session=recHost(&host,&n);
    Byte *app=pointerAt(rec.app);
    const U *c=wordAt(rec.counters);
    const Byte *flags=(const Byte *)c;
    int rng=watch.reported==REC_RNG;
    if(!watch.active || !session || !recRoster(session,host,n,0) ||
       *wordAt(rec.turnLock)!=~0u || !recMemory(app,0x6f4) || field(app,0x6f0)!=f->self ||
       c[10]!=n || c[1]!=(initial && rng?n-1:0) || c[6] || flags[19] || flags[23] ||
       *wordAt(rec.flushCount)!=n || c[0]!=(initial && !rng?n-1:0) ||
       !!flags[22]!=initial)return 0;
    if(rng && (!rngEnabled || wake.rngSlot>=64 || rngMissing()!=wake.rngSlot ||
               !wakeDispatchValid(&wakePath) || !rngDispatchValid() || !rngCurrent()))return 0;
    if(*wordAt(wakePath.aiTurn)!=(initial?recTurn:~0u)){
        report("wake unexpected AI turn",*wordAt(wakePath.aiTurn));return 0;
    }
    return session;
}
static void wakeFrame(C5MLCall *f,U now){
    U stage=wake.phase;
    int rng=watch.reported==REC_RNG;
    if(orderStage && (!rng || (stage==WakeWatch && !rngEligible(&wake,&watch,now)))){
        wakeStop("wake order no longer eligible",stage);return;
    }
    if(stage==WakeWatch){
        if(rng){
            if(!rngEnabled || now-wake.at<1000 || !rngEligible(&wake,&watch,now))return;
        }else if(!wakeEnabled || !wakeEligible(&wake,&watch,now))return;
    }else{
        if(stage==WakeFollow)return;
        if(now-wake.at>WakeTimeout){wakeStop("wake timeout phase",stage);return;}
        if(stage==WakeLast)return; // Observe genuine barriers only. No retries.
        if(stage==WakeLocal && !wake.localReady){
            if(orderStage && now-orderAt>=SliceBudget)releaseSlice();
            return;
        }
    }
    U *session=wakeContext(f,stage==WakeWatch);
    if(!session){
        report("wake context changed, phase",stage);releaseSlice();wake.phase=WakeOff;return;
    }
    if(stage==WakeWatch && rng && orderWait(now))return;
    wakeBusy=1;
    if(stage==WakeWatch){
        wakeAttempt=1;wakeTurn=recTurn;wakeSession=recSession;
        wake.phase=WakeLocal;wake.at=now;
        if(rng)report("wake RNG retry, slot",wake.rngSlot);
        else report("wake one missing guest, slot",wake.lag);
        if(!wakeOwnReady(session,watch.host))wakeStop("wake local send failed",watch.host);
    }else if(stage==WakeLocal && wake.acks==1){
        wake.phase=WakeGroup;wake.at=now;
        report("wake local reset verified, turn",recTurn);
        for(U i=0;i<64;i++){
            if(!watch.seen[i] || i==watch.host || i==wake.lag)continue;
            if(wake.phase!=WakeGroup || wakeContext(f,0)!=session || !wakeOwnReady(session,i)){
                wakeStop("wake group interrupted at slot",i);break;
            }
        }
        orderSent(tickMs());
    }else if(stage==WakeGroup && rng && wake.acks==watch.n){
        // All original AI turn stamps were verified again above. The stock
        // sender reads the active player and turn itself. No RNG data is sent
        // by the mod, and only the engine can complete the new barrier.
        wake.phase=WakeLast;wake.at=now;
        ((void (__cdecl *)(void))address(rngPath.send))();
        report("wake RNG host AI sent, turn",recTurn);
    }else if(stage==WakeGroup && !rng && wake.acks+1==watch.n){
        wake.phase=WakeLast;wake.at=now;
        report("wake group ready, final slot",wake.lag);
        if(!wakeOwnReady(session,wake.lag))wakeStop("wake final send failed",wake.lag);
    }
    wakeBusy=0;
}
