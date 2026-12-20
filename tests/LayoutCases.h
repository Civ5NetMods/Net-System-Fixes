#include "../src/FixLayout.h"
static void layoutCases(const CivImage *im,unsigned *out){
    TimerLayout t;FrameLayout f;
    if(timerLayout(im,&t)){out[0]=t.slot;out[1]=t.method;out[2]=t.queues;}
    out[3]=timerCaller(im);
    if(frameLayout(im,&f)){
        LobbyLayout lobby;
        __builtin_memcpy(out+4,&f,sizeof f);
        if(lobbyLayout(im,&f,&lobby))__builtin_memcpy(out+28,&lobby,sizeof lobby);
    }
}
