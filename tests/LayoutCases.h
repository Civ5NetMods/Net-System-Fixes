#include "../src/FixLayout.h"
#include "../src/RecoveryLayout.h"
#include "../src/WakeLayout.h"
#include "../src/RngLayout.h"
static void layoutCases(const CivImage *im,unsigned *out){
    TimerLayout t;FrameLayout f;
    if(timerLayout(im,&t)){out[0]=t.slot;out[1]=t.method;out[2]=t.queues;}
    out[3]=timerCaller(im);
    RecoveryLayout rec;
    if(recoveryLayout(im,&rec)){
        for(unsigned i=0;i<RecHooks;i++)out[32+i]=rec.slots[i];
        out[38]=rec.flushCount;
        WakeLayout w;
        if(wakeLayout(im,&rec,&w)){
            out[39]=rec.flush;
            RngLayout rng;
            // Index 3 holds the GameCore-only caller for DLLs.
            if(rngLayout(im,&rec,&w,&rng))out[3]=rng.send;
        }
    }
    if(frameLayout(im,&f)){
        LobbyLayout lobby;
        __builtin_memcpy(out+4,&f,sizeof f);
        if(lobbyLayout(im,&f,&lobby))__builtin_memcpy(out+28,&lobby,sizeof lobby);
    }
}
