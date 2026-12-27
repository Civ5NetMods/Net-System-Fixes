#pragma once
#include "RecoveryLayout.h"
#include "Recovery.h"
WIN U __stdcall GetCurrentThreadId(void);
WIN U __stdcall GetPrivateProfileIntW(const W *,const W *,int,const W *);
static RecoveryLayout rec;
static Recovery watch;
static U recThread,recTurn,recSession,recProbe,recTokens[64];
static int recRequested,recEnabled;
static int recoveryRequested(void){
    W path[360];
    static const W suffix[]=L"\\My Games\\Sid Meier's Civilization 5\\NetSystemFixes.ini";
    if(SHGetFolderPathW(0,5,0,0,path))return 0;
    U n=0;
    while(n<260 && path[n])++n;
    if(n>=260)return 0;
    for(U i=0;i<sizeof suffix/sizeof *suffix;i++)path[n+i]=suffix[i];
    return GetPrivateProfileIntW(L"NetSystemFixes",L"ResyncDiagnostics",0,path)==1;
}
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
// Only observe the normal host loopback. Never send or consume a message.
static int recLoad(C5MLCall *f){
    if(GetCurrentThreadId()!=recThread || !recMemory(f->self,80))return 0;
    const U *msg=f->self;
    if(msg[17]==msg[18])return 0;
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
    report("resync monitoring turn",turn);
    report("resync players",n);
    report("resync snapshot bytes",msg[18]-msg[17]);
    return 0;
}
static int recMessage(C5MLCall *f,U kind){
    if(GetCurrentThreadId()!=recThread || !watch.active || f->args[0]!=recSession)return 0;
    const U *msg=f->self;
    U id=msg[7];
    if(id>=64 || (id!=watch.host && !recTokens[id]))return 0;
    if((kind==RecReady || kind==RecOption) && msg[12]!=id)return 0;
    U ready=watch.ready,barriers=watch.barriers,now=tickMs();
    recObserve(&watch,kind,id,kind==RecOption?msg[13]:0,now);
    if(ready!=watch.ready){
        // This is a raw engine count, not a set of distinct recipients.
        U count=*wordAt(rec.flushCount);
        if(id!=watch.host && watch.firstGuest==~0u){
            watch.firstGuest=id;watch.firstFlush=count;
            if(count<watch.n)report("resync guest ready before Flush, slot",id);
        }
        report("resync ready slot",id);
        report("resync Flush count at ready",count);
        if(watch.options[id]==0x7ff)report("resync options before ready, slot",id);
        if(watch.ready==watch.n)report("resync all ready after local load, ms",now-watch.started);
    }
    if(barriers!=watch.barriers)report("resync barrier slot",id);
    if(!watch.active)report("resync observation ended, event",kind);
    return 0;
}
static int recOptions(C5MLCall *f){return recMessage(f,RecOption);}
static int recReady(C5MLCall *f){return recMessage(f,RecReady);}
static int recBarrier(C5MLCall *f){return recMessage(f,RecBarrier);}
static int recDone(C5MLCall *f){return recMessage(f,RecDone);}

static int recFrame(C5MLCall *f){
    if(GetCurrentThreadId()!=recThread || !watch.active)return 0;
    U now=tickMs();
    if(now-recProbe<100)return 0;
    recProbe=now;
    if(now-watch.started>600000 || (watch.ready==watch.n && now-watch.lastReady>REC_WINDOW)){
        watch.active=0;report("resync observation expired, ready players",watch.ready);return 0;
    }
    if(watch.ready!=watch.n || watch.reported)return 0;
    const U *c=wordAt(rec.counters);
    if(watch.entered[watch.host] && (!((const Byte *)c)[22] || c[6])){
        watch.active=0;report("resync transition continued, turn",recTurn);return 0;
    }
    U reason=recCandidate(&watch,now,c[0],c[1]);
    if(!reason)return 0;
    U host,n;
    U *session=recHost(&host,&n);
    Byte *app=pointerAt(rec.app);
    if(!session || !recRoster(session,host,n,0) || c[10]!=n || *wordAt(rec.turnLock)!=~0u ||
       !app || field(app,0x6f0)!=f->self){
        watch.active=0;report("resync observation cancelled, turn",recTurn);return 0;
    }
    watch.reported=reason;
    report(reason==REC_EARLY?"resync stalled after early options, turn":"resync stalled at RNG, turn",recTurn);
    report("resync barrier count",watch.barriers);
    report("resync RNG count",c[1]);
    for(U i=0;i<64;i++)
        if(watch.seen[i] && !watch.entered[i])report("resync missing barrier slot",i);
    return 0;
}
