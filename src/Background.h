#pragma once
// Civ V Steam 1.0.3.279 DX9. These are preferred image addresses. Only
// use them after the loader has matched the entire executable's SHA-256.
enum {
    FrameSlot=0x931204, FrameMethod=0x4d0a20, App=0xb39238,
    Device=0x2c6d2a0, GameView=0x941518, Network=0x2c61084,
    NetProxy=0x5b83504, Clock=0x5b8350c,
    LastFrame=0xb3a2e0, TimeLow=0xb3a2d8, TimeHigh=0xb3a2dc,
    PublicLow=0x2885320, PublicHigh=0x2885324, Playback=0x2885330,
    Prepare=0x4c9c60, FirstQueue=0x2885380, DrainFirst=0x4cde50,
    CoreQueue=0x2885600, DrainCore=0x4ced50,
    ViewQueue=0x2884880, DrainView=0x4cda10,
    DrainEvents=0x4c7710, UpdateView=0x500380,
    IntervalMs=50
};
#define NSP_LOAD(p) __atomic_load_n((p),__ATOMIC_ACQUIRE)
static Byte *exe;
static Byte *address(U preferred){return exe+(preferred-0x400000);}
static U *wordAt(U va){return (U *)address(va);}
static Byte *pointerAt(U va){return *(Byte **)address(va);}
static Byte *field(Byte *object,U offset){return *(Byte **)(object+offset);}
static int liveView(Byte *app,Byte *state){
    if(!app || pointerAt(App)!=app || !state || field(app,0x6f0)!=state ||
       field(app,0x6f4) || app[0x13b0] || (app[0x938]&1) ||
       field(state,0)!=address(GameView) || !state[0x1c0] ||
       !field(app,0x1460) || !pointerAt(Clock) || !pointerAt(NetProxy))return 0;
    Byte *net=pointerAt(Network);
    return net && field(net,0) && field(net,8);
}
// No new worker. Run on the original frame thread after Civ V handled Steam,
// audio and D3D recovery. Only handle a skipped frame in an active match.
// Let GameViewState::Update keep its own network, GameCore and job barriers.
// Do not call the draw method, the renderer's frame submission or Present.
static int advance(Byte *app,U now,U elapsed){
    Byte *state=field(app,0x6f0);
    if(!liveView(app,state) || (*wordAt(Playback)&2))return 0;
    U index=NSP_LOAD(queues);
    if(index>1 || NSP_LOAD(queues+0x1001000/4))return 0;
    U *queue=queues+(0xc80+index*0x800180)/4;
    U epoch=NSP_LOAD(queue+NSP_EPOCH);
    U *active=queue+(epoch&1)*(NSP_STRIDE/4);
    U used=NSP_LOAD(active);
    if(used>NSP_CAPACITY || used%NSP_RECORD)return 0;

    // Mirror the two clock copies updated in the foreground. The first
    // restored frame must not count the time spent in the background twice.
    U low=*wordAt(TimeLow)+elapsed,high=*wordAt(TimeHigh)+(low<elapsed);
    *wordAt(TimeLow)=*wordAt(PublicLow)=low;
    *wordAt(TimeHigh)=*wordAt(PublicHigh)=high;
    *wordAt(LastFrame)=now;
    dispatch(Prepare,app);
    float seconds=(float)elapsed*0.001f;
    // Reserve the ordinary type-2 frame record without exceeding capacity.
    // On a full buffer drain existing events first and skip this one tick.
    if(used<NSP_CAPACITY && NSP_LOAD(queue+NSP_EPOCH)==epoch &&
       __atomic_compare_exchange_n(active,&used,used+NSP_RECORD,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
        U *r=active+(used+NSP_RECORD)/4;
        r[0]=NSP_RECORD;r[1]=2;r[2]=r[3]=0;r[4]=now;
        __builtin_memcpy(r+5,&seconds,sizeof seconds);
    }
    dispatch(DrainFirst,address(FirstQueue));
    Byte *core=field(app,0x1460);
    if(core && !coreBusy(core))dispatch(DrainCore,address(CoreQueue));
    dispatch(DrainView,address(ViewQueue));
    dispatch(DrainEvents,queues);
    // A disconnect during event dispatch can retire the current view.
    if(!liveView(app,state))return 0;
    updateView(state,seconds);
    return 1;
}
static struct {
    U probe,stamp,steps;
    int seen,lost,inside;
} bg;
static int afterFrame(C5MLCall *f){
    Byte *app=f->self;
    if(!f->result || bg.inside || !app || pointerAt(App)!=app)return 0;
    U now=tickMs();
    if(bg.seen && now-bg.probe<IntervalMs)return 0;
    bg.inside=1;
    U stamp=*wordAt(LastFrame);
    int stalled=bg.seen && stamp==bg.stamp && now-stamp>=IntervalMs;
    if(!bg.seen)report("dx9 frame hook active, max steps per second",1000/IntervalMs);
    bg.seen=1;
    bg.probe=now;
    if(stalled && lostInBackground(pointerAt(Device))){
        if(!bg.lost){
            bg.lost=1;
            bg.steps=0;
            report("dx9 device lost in background",0);
        }
        if(advance(app,now,now-stamp)){
            ++bg.steps;
            if(bg.steps==1 || bg.steps%200==0)report("background steps",bg.steps);
        }
    }else if(bg.lost){
        report("background ended, steps",bg.steps);
        bg.lost=0;
    }
    bg.stamp=*wordAt(LastFrame);
    bg.inside=0;
    return 0;
}

#undef NSP_LOAD
