#pragma once
#include "RecoveryLayout.h"
#include "Recovery.h"
WIN U __stdcall GetCurrentThreadId(void);
WIN U __stdcall GetPrivateProfileIntW(const W *,const W *,int,const W *);
WIN U __stdcall GetEnvironmentVariableW(const W *,W *,U);
WIN int __stdcall SetEnvironmentVariableW(const W *,const W *);
static RecoveryLayout rec;
static Recovery watch;
static U recThread,recTurn,recSession,recBytes,recTag,recProbe,recTokens[64];
static int recBusy,recRequested,recEnabled;
static int recoveryRequested(void){
    W path[360];
    static const W suffix[]=L"\\My Games\\Sid Meier's Civilization 5\\NetSystemFixes.ini";
    if(SHGetFolderPathW(0,5,0,0,path))return 0;
    U n=0;
    while(n<260 && path[n])++n;
    if(n>=260)return 0;
    for(U i=0;i<sizeof suffix/sizeof *suffix;i++)path[n+i]=suffix[i];
    return GetPrivateProfileIntW(L"NetSystemFixes",L"ResyncRecovery",0,path)==1;
}
static int recMemory(const void *p,U n){
    U a=(U)p;
    CivPage m;
    if(a<65536 || a+n<a || VirtualQuery(p,&m,sizeof m)!=sizeof m ||
       m.state!=0x1000 || (m.protect&0x100) || !(m.protect&0xee))return 0;
    U delta=a-(U)m.base;
    return delta<m.size && n<=m.size-delta;
}
static int recCode(U p){
    CivPage m;
    return p>=65536 && VirtualQuery((void *)p,&m,sizeof m)==sizeof m &&
           m.state==0x1000 && !(m.protect&0x100) && (m.protect&0xf0);
}
static U recGameTurn(void){
    typedef U *(__cdecl *Ref)(U *);
    typedef U (__stdcall *Getter)(U *);
    typedef void (__stdcall *Release)(U *);
    if(!recCode(*wordAt(rec.context)))return ~0u;
    U *g=0;
    ((Ref)address(rec.game))((U *)&g);
    if(!recMemory(g,4))return ~0u;
    U *v=(U *)g[0];
    if(!recMemory(v,24) || !recCode(v[1]))return ~0u;
    U turn=recCode(v[5])?((Getter)v[5])(g):~0u;
    ((Release)v[1])(g);
    return turn;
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
// A short-lived content fingerprint for comparing the save read by the
// stock constructor to the original load. Never store the save or its path.
static int recSnapshot(const U *msg,U *tag,U *len){
    if(msg[0]!=(U)address(rec.slots[RecFull]-16) || msg[4]!=0x79 || msg[13]!=msg[14] ||
       !msg[17] || msg[18]<=msg[17] || msg[19]<msg[18])return 0;
    const Byte *data=(const Byte *)msg[17];
    *len=msg[18]-msg[17];
    if(!recMemory(data,*len))return 0;
    U h=2166136261u;
    for(U i=0;i<*len;i++)h=(h^data[i])*16777619u;
    *tag=h;
    return 1;
}
// This marker belongs to this process only. Keep the retry limit even if the
// game unloads and reopens the entire module along with the Lua context.
static int recOnce(U turn,U key,int commit){
    static const W name[]=L"C5ML_NSF_RELOAD";
    W value[17],old[18];
    for(U i=0;i<16;i++){
        value[i]=L"0123456789ABCDEF"[(i<8?turn:key)&15];
        if(i<8)turn>>=4;else key>>=4;
    }
    value[16]=0;
    if(GetEnvironmentVariableW(name,old,18)==16){
        U i=0;
        while(i<16 && old[i]==value[i])++i;
        if(i==16)return 0;
    }
    return !commit || SetEnvironmentVariableW(name,value);
}
static int recLoad(C5MLCall *f){
    if(GetCurrentThreadId()!=recThread || !recMemory(f->self,80))return 0;
    const U *msg=f->self;
    if(msg[17]==msg[18])return 0; // ordinary empty request, possibly from another peer
    watch.active=0;
    U host,n;
    U *session=recHost(&host,&n);
    if(!session || f->args[0]!=(U)session || msg[7]!=host || msg[13]!=msg[14])return 0;
    U turn=*wordAt(rec.turnLock);
    if(turn>=0x7fffffffu || !recOnce(turn,(U)session,0)){
        report("recovery skipped, already attempted or no host turn",turn);return 0;
    }
    if(!recRoster(session,host,n,1) || !recSnapshot(msg,&recTag,&recBytes)){
        report("recovery skipped, roster or snapshot unavailable",turn);return 0;
    }
    recTurn=turn;recSession=(U)session;
    recProbe=tickMs();recStart(&watch,n,host,recProbe);
    report("recovery monitoring turn",turn);
    return 0;
}
static int recMessage(C5MLCall *f,U kind){
    if(GetCurrentThreadId()!=recThread || !watch.active || f->args[0]!=recSession)return 0;
    const U *msg=f->self;
    U id=msg[7];
    if(id>=64 || (id!=watch.host && !recTokens[id]))return 0;
    if((kind==RecReady || kind==RecOption) && msg[12]!=id)return 0;
    U n=watch.ready;
    recObserve(&watch,kind,id,kind==RecOption?msg[13]:0,tickMs());
    if(n!=watch.n && watch.ready==watch.n)report("recovery ready players",watch.n);
    if(!watch.active)report("recovery observation ended, event",kind);
    return 0;
}
static int recOptions(C5MLCall *f){return recMessage(f,RecOption);}
static int recReady(C5MLCall *f){return recMessage(f,RecReady);}
static int recBarrier(C5MLCall *f){return recMessage(f,RecBarrier);}
static int recDone(C5MLCall *f){return recMessage(f,RecDone);}

static int recCurrent(U reason,U now){
    U host,n;
    U *session=recHost(&host,&n);
    const U *c=wordAt(rec.counters);
    const Byte *flags=(const Byte *)c;
    return session && recRoster(session,host,n,0) && c[10]==n && flags[22]==1 && !flags[23] &&
           !c[6] && !flags[19] && *wordAt(rec.turnLock)==~0u &&
           recCandidate(&watch,now,c[0],c[1])==reason && recGameTurn()==recTurn;
}
// Reuse the game's own descriptor and constructors. Only the normal empty
// request goes on the wire. The host still performs its full stock checks,
// reads the snapshot, broadcasts it and handles its own loopback.
static int recRequest(U reason){
    typedef void (__thiscall *Init)(U *);
    typedef void (__thiscall *Create)(U *,const void *,const void *);
    typedef void (__thiscall *Send)(void *,U *);
    Init dispose=(Init)address(rec.dispose);
    Create create=(Create)address(rec.create);
    U msg[20],desc[0x218/4],tag,len;
    if(!*(W *)address(rec.descriptor))return 0;
    create(msg,address(rec.descriptor),0);
    int ok=recSnapshot(msg,&tag,&len) && len==recBytes && tag==recTag;
    dispose(msg);
    if(!ok || !recCurrent(reason,tickMs()))return 0;
    ((Init)address(rec.empty))(desc);
    create(msg,desc,0);
    ok=msg[0]==(U)address(rec.slots[RecFull]-16) && msg[4]==0x79 &&
       msg[13]==msg[14] && msg[17]==msg[18] && recOnce(recTurn,recSession,1);
    if(ok){
        watch.consumed=1;watch.active=0;
        report(reason==REC_EARLY?"recovery request early start, turn":"recovery request RNG, turn",recTurn);
        ((Send)address(rec.send))(pointerAt(rec.manager),msg);
    }
    dispose(msg);
    ((Init)address(rec.release))(desc);
    return ok;
}
static int recFrame(C5MLCall *f){
    if(GetCurrentThreadId()!=recThread || !watch.active || recBusy)return 0;
    U now=tickMs();
    if(now-recProbe<100)return 0;
    recProbe=now;
    if(now-watch.started>600000 || (watch.ready==watch.n && now-watch.lastReady>REC_WINDOW)){
        watch.active=0;report("recovery observation expired, ready players",watch.ready);return 0;
    }
    if(watch.ready!=watch.n)return 0;
    const U *c=wordAt(rec.counters);
    if(watch.entered[watch.host] && (!((const Byte *)c)[22] || c[6])){
        watch.active=0;report("recovery skipped, transition continued",recTurn);return 0;
    }
    if(now-watch.lastReady<REC_WAIT)return 0;
    U reason=recCandidate(&watch,now,c[0],c[1]);
    Byte *app=pointerAt(rec.app);
    if(!reason || !app || field(app,0x6f0)!=f->self || field(app,0x6f4) ||
       app[0x13b0] || !field(app,0x1460))return 0;
    recBusy=1;
    report("recovery barrier count",watch.barriers);
    report("recovery RNG count",c[1]);
    if(!recCurrent(reason,now) || !recRequest(reason)){
        watch.active=0;report("recovery cancelled, state or save changed, turn",recTurn);
    }
    recBusy=0;
    return 0;
}
