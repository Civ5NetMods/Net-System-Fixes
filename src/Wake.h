#pragma once
#include "Recovery.h"

// Track a single snapshot. Nothing below writes to the game's counters.
// A profile is a *sequence*, not just the set of options it contains.
enum { WakeOff, WakeWatch, WakeLocal, WakeGroup, WakeLast, WakeFollow };
enum { WakeTimeout=15000, WakeProfile=12 };
typedef struct {
    unsigned phase,lag,at,quiet,suffix,acks,localReady,fresh;
    unsigned rngSlot;
    unsigned char first[64],again[64],sent[64],arrived[64];
} Wake;
static inline void wakeBegin(Wake *s,unsigned now){
    s->phase=WakeWatch;s->at=s->quiet=now;s->lag=64;
    s->rngSlot=64;
    s->suffix=s->acks=s->localReady=s->fresh=0;
    for(unsigned i=0;i<64;i++)s->first[i]=s->again[i]=s->sent[i]=s->arrived[i]=0;
}
static inline int wakeOption(unsigned *suffix,unsigned char *count,unsigned opt){
    if(*count>=WakeProfile)return 0;
    if(*count<11){if(opt!=*count)return 0;}
    else{
        if(opt<11 || (*suffix && opt!=*suffix))return 0;
        *suffix=opt;
    }
    ++*count;
    return 1;
}
// Observe before recObserve updates Ready and Barrier membership.
static inline int wakeAccept(Wake *s,const Recovery *w,unsigned event,unsigned id,unsigned opt,unsigned now){
    if(s->phase==WakeOff)return 1;
    if(id>=64 || event==RecDone)return 0;
    if(s->phase==WakeWatch){
        s->quiet=now;
        if(event==RecOption){
            if(w->entered[id])return 0;
            if(!w->seen[id]){
                if(id==w->host || (s->lag!=64 && s->lag!=id))return 0;
                s->lag=id;
            }else if(s->lag==id)return 0;
            return wakeOption(&s->suffix,s->first+id,opt);
        }
        if(event==RecReady)
            return !w->seen[id] && (id!=s->lag || s->first[id]==WakeProfile);
        if(event==RecBarrier)
            return w->ready==w->n && w->seen[id] && !w->entered[id] &&
                   id!=s->lag && s->first[id]==WakeProfile;
        return 0;
    }
    if(!w->seen[id])return 0;
    if(event==RecReady){
        if(s->phase!=WakeLocal || id!=w->host || s->localReady || !s->sent[id])return 0;
        s->localReady=1;
        return 1;
    }
    if(event==RecOption){
        if(!s->localReady || !s->sent[id] || !wakeOption(&s->suffix,s->again+id,opt))return 0;
        if(s->again[id]==WakeProfile)++s->acks;
        return 1;
    }
    if(event==RecBarrier && s->phase>=WakeLast && !s->arrived[id] && s->again[id]==WakeProfile){
        s->arrived[id]=1;++s->fresh;
        if(s->fresh==w->n)s->phase=WakeFollow;
        return 1;
    }
    return 0;
}
static inline int wakeEligible(const Wake *s,const Recovery *w,unsigned now){
    if(s->phase!=WakeWatch || w->reported!=REC_EARLY || w->n<3 || w->ready!=w->n ||
       w->barriers+1!=w->n || s->lag>=64 || !w->seen[s->lag] || w->entered[s->lag] ||
       now-s->quiet<REC_WAIT || now-w->lastReady>WakeTimeout)return 0;
    for(unsigned i=0;i<64;i++)if(w->seen[i] && s->first[i]!=WakeProfile)return 0;
    return 1;
}
// Every peer already crossed the barrier on this path. No final guest
// is held back and the early-profile path remains mutually exclusive.
static inline int rngEligible(const Wake *s,const Recovery *w,unsigned now){
    if(s->phase!=WakeWatch || w->reported!=REC_RNG || w->n<3 || w->ready!=w->n ||
       w->barriers!=w->n || s->lag!=64 || now-s->quiet<REC_WAIT ||
       now-w->lastReady>WakeTimeout)return 0;
    for(unsigned i=0;i<64;i++)
        if(w->seen[i] && (!w->entered[i] || s->first[i]!=WakeProfile))return 0;
    return 1;
}
