#pragma once
// No game pointers or network messages are retained. Slots refer to this
// particular load only. A complete option batch normally enumerates 0..10
// and one extra option whose number is build dependent.
typedef struct {
    unsigned n,host,ready,barriers,lastReady,started,active,reported;
    unsigned firstGuest,firstFlush;
    unsigned char seen[64],entered[64];
    unsigned short options[64];
} Recovery;
enum { REC_EARLY=1, REC_RNG, REC_WAIT=5000, REC_WINDOW=120000 };
static inline void recStart(Recovery *w,unsigned n,unsigned host,unsigned now){
    w->n=n;w->host=host;w->ready=w->barriers=w->reported=0;
    w->lastReady=w->started=now;
    w->firstGuest=w->firstFlush=~0u;
    w->active=n>=2 && n<=64 && host<64;
    for(unsigned i=0;i<64;i++){w->seen[i]=w->entered[i]=0;w->options[i]=0;}
}
static inline void recObserve(Recovery *w,unsigned event,unsigned id,unsigned opt,unsigned now){
    if(!w->active || id>=64)return;
    if(event==RecOption && !w->seen[id] && id!=w->host && opt<11)
        w->options[id]|=(unsigned short)(1u<<opt);
    if(event==RecReady && !w->seen[id]){
        if(w->ready==w->n){w->active=0;return;}
        w->seen[id]=1;w->ready++;w->lastReady=now;
    }
    // The engine resets the previous barrier on the last Ready.
    if(w->ready!=w->n || !w->seen[id])return;
    if(event==RecBarrier && !w->entered[id]){w->entered[id]=1;w->barriers++;}
    if(event==RecDone && w->barriers)w->active=0;
}
static inline unsigned recCandidate(Recovery *w,unsigned now,unsigned barriers,unsigned checks){
    if(!w->active || w->reported || w->ready!=w->n || !w->entered[w->host] ||
       now-w->lastReady<REC_WAIT || now-w->lastReady>REC_WINDOW)return 0;
    if(w->barriers==w->n)return !barriers && checks && checks<w->n ? REC_RNG:0;
    if(barriers!=w->barriers)return 0;
    for(unsigned i=0;i<64;i++)
        if(w->seen[i] && !w->entered[i] && w->options[i]==0x7ff)return REC_EARLY;
    return 0;
}
