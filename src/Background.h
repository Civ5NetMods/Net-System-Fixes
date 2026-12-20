#pragma once
#include "FixLayout.h"
static FrameLayout layout;
static LobbyLayout lobby;
enum {IntervalMs=50};
#define NSP_LOAD(p) __atomic_load_n((p),__ATOMIC_ACQUIRE)
static Byte *exe;
static Byte *address(U rva){return exe+rva;}
static U *wordAt(U va){return (U *)address(va);}
static Byte *pointerAt(U va){return *(Byte **)address(va);}
static Byte *field(Byte *object,U offset){return *(Byte **)(object+offset);}
enum {MatchStep=1,LobbyStep=2};
typedef struct {Byte *state,*net,*session,*ui;} BackgroundView;
static int liveView(Byte *app,const BackgroundView *v){
    if(pointerAt(layout.App)!=app || !v->state || field(app,0x6f0)!=v->state ||
       field(app,0x6f4) || app[0x13b0] || (app[0x938]&1) ||
       !pointerAt(layout.Clock) || !pointerAt(layout.NetProxy) ||
       !v->session || pointerAt(layout.Network)!=v->net || field(v->net,0)!=v->session)return 0;
    Byte *type=field(v->state,0);
    if(type==address(layout.GameView))
        return v->state[0x1c0] && field(app,0x1460) && field(v->net,8) ? MatchStep : 0;
    // The front end can host an empty room before a match or any guest exists.
    if(v->ui && type==address(lobby.Menu) && pointerAt(lobby.UI)==v->ui)return LobbyStep;
    return 0;
}
// Steam, audio and device recovery have already run on the frame thread.
// Resume only the skipped updates, never draw, Present or transition states.
static int advance(Byte *app,U now,U elapsed){
    Byte *net=pointerAt(layout.Network);
    if(!net || (*wordAt(layout.Playback)&2))return 0;
    BackgroundView v={field(app,0x6f0),net,field(net,0),lobby.Menu?pointerAt(lobby.UI):0};
    int mode=liveView(app,&v);
    if(!mode)return 0;
    U index=NSP_LOAD(queues);
    if(index>1 || NSP_LOAD(queues+0x1001000/4))return 0;
    U *queue=queues+(0xc80+index*0x800180)/4;
    U epoch=NSP_LOAD(queue+NSP_EPOCH);
    U *active=queue+(epoch&1)*(NSP_STRIDE/4);
    U used=NSP_LOAD(active);
    if(used>NSP_CAPACITY || used%NSP_RECORD)return 0;

    // Mirror the two clock copies updated in the foreground. The first
    // restored frame must not count the time spent in the background twice.
    U low=*wordAt(layout.TimeLow)+elapsed,high=*wordAt(layout.TimeHigh)+(low<elapsed);
    *wordAt(layout.TimeLow)=*wordAt(layout.PublicLow)=low;
    *wordAt(layout.TimeHigh)=*wordAt(layout.PublicHigh)=high;
    *wordAt(layout.LastFrame)=now;
    dispatch(layout.Prepare,app);
    float seconds=(float)elapsed*0.001f;
    // Reserve the ordinary type-2 frame record without exceeding capacity.
    // On a full buffer drain existing events first and skip this one tick.
    if(used<NSP_CAPACITY && NSP_LOAD(queue+NSP_EPOCH)==epoch &&
       __atomic_compare_exchange_n(active,&used,used+NSP_RECORD,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
        U *r=active+(used+NSP_RECORD)/4;
        r[0]=NSP_RECORD;r[1]=2;r[2]=r[3]=0;r[4]=now;
        __builtin_memcpy(r+5,&seconds,sizeof seconds);
    }
    dispatch(layout.DrainFirst,address(layout.FirstQueue));
    Byte *core=field(app,0x1460);
    if(core && !coreBusy(core))dispatch(layout.DrainCore,address(layout.CoreQueue));
    dispatch(layout.DrainView,address(layout.ViewQueue));
    dispatch(layout.DrainEvents,queues);
    // A disconnect during event dispatch can retire the current view.
    if(liveView(app,&v)!=mode)return 0;
    if(mode==MatchStep){
        runUpdate(layout.UpdateView,v.state,seconds);
    }else{
        runUpdate(lobby.UpdateMenu,v.state,seconds);
        // A network callback can leave the room or begin loading a match.
        if(liveView(app,&v)!=LobbyStep)return 0;
        runUpdate(lobby.UpdateUI,v.ui,seconds);
    }
    return mode;
}
static struct {
    U probe,stamp,steps;
    int seen,lost,inside,mode;
} bg;
static int afterFrame(C5MLCall *f){
    Byte *app=f->self;
    if(!f->result || bg.inside || !app || pointerAt(layout.App)!=app)return 0;
    U now=tickMs();
    if(bg.seen && now-bg.probe<IntervalMs)return 0;
    bg.inside=1;
    U stamp=*wordAt(layout.LastFrame);
    int stalled=bg.seen && stamp==bg.stamp && now-stamp>=IntervalMs;
    if(!bg.seen)report("dx9 frame hook active, max steps per second",1000/IntervalMs);
    bg.seen=1;
    bg.probe=now;
    if(stalled && lostInBackground(pointerAt(layout.Device))){
        if(!bg.lost){
            bg.lost=1;
            bg.steps=0;bg.mode=0;
            report("dx9 device lost in background",0);
        }
        int mode=advance(app,now,now-stamp);
        if(mode){
            ++bg.steps;
            if(mode!=bg.mode || bg.steps%200==0)
                report(mode==LobbyStep?"lobby background steps":"background steps",bg.steps);
            bg.mode=mode;
        }
    }else if(bg.lost){
        report("background ended, steps",bg.steps);
        bg.lost=0;
    }
    bg.stamp=*wordAt(layout.LastFrame);
    bg.inside=0;
    return 0;
}

#undef NSP_LOAD
