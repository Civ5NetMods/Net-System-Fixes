#pragma once
#include "JoinLayout.h"

// The roster counted by NetPlayerReady must not grow between the host's
// snapshot and the final reply. Never retain a payload or a peer object.
static JoinLayout joinPath;
static int joinEnabled;
static struct { U manager,room,key,channel,reported; } joinWindow;

static int joinCurrent(U *net,U *room,U *session){
    return recMemory(room,16) && net[2]==(U)room &&
        room[0]==(U)address(joinPath.slot-20) && room[2]==2 &&
        room[3]==session[1] && room[1]==session[2];
}
static void joinBegin(U *session){
    if(!joinEnabled)return;
    U *net=(U *)pointerAt(rec.manager);
    U *room=(U *)net[2];
    if(!joinCurrent(net,room,session))return;
    joinWindow.manager=(U)net;
    joinWindow.room=(U)room;
    joinWindow.key=room[3];
    joinWindow.channel=room[1];
    joinWindow.reported=0;
}
static int joinPending(C5MLCall *f){
    if(!joinEnabled || !recEnabled || GetCurrentThreadId()!=recThread ||
       !joinWindow.room || (U)f->self!=joinWindow.room || !watch.active ||
       watch.ready>=watch.n || tickMs()-watch.started>600000)return 0;
    U host,n,*session=recHost(&host,&n),*room=f->self;
    U *net=(U *)pointerAt(rec.manager);
    if(!session || (U)session!=recSession || host!=watch.host ||
       (U)net!=joinWindow.manager || !joinCurrent(net,room,session) ||
       room[3]!=joinWindow.key || room[1]!=joinWindow.channel ||
       n>watch.n)return 0;
    // A guest may have left. Do not keep a smaller room closed once
    // the remaining original members have all answered.
    if(n<watch.n){
        U present=1;
        int pending=!watch.seen[host];
        for(U i=0;i<64;i++)if(i!=host){
            U connection=recConnection(session,i);
            if(!connection)continue;
            if(connection!=recTokens[i])return 0;
            ++present;
            if(!watch.seen[i])pending=1;
        }
        if(present!=n || !pending){joinWindow.room=0;return 0;}
    }
    return 1;
}
static int joinAttempt(C5MLCall *f){
    // A previous filter (e.g. Host Guard) may already have rejected this
    // account. Leave that call alone. Four-byte peer handshakes are unrelated.
    if(f->args[2]<=4 || !f->args[0] || !f->args[1] || !joinPending(f))return 0;
    typedef int (__thiscall *Admission)(void *,void *,const void *,U);
    Admission original=(Admission)address(joinPath.method);
    f->result=original(f->self,(void *)f->args[0],0,0);
    if(!joinWindow.reported){
        joinWindow.reported=1;
        report("refused new connection during resync, turn",recTurn);
    }
    return 1;
}
