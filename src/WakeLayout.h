#pragma once
#include "RecoveryLayout.h"

// Only the host's own Ready, built by the same constructor used after loading.
// Use the normal manager entry, including any managed dispatch observers.
typedef struct {unsigned current,create,notify,aiTurn,direct,game,context;} WakeLayout;
static inline int wakeLayout(const CivImage *im,const RecoveryLayout *r,WakeLayout *out){
    typedef unsigned N;
    static const unsigned short load[]={2,7,17,28,33},ctor[]={6,23},base[]={16};
    static const unsigned short send[]={2,16},gate[]={2,11,19,25},ai[]={7,13},clear[]={2,8};
    static const unsigned short tiny[]={14,48,85,137,185,201},large[]={14,48,87,128,164,185};
    N ready=r->methods[RecReady],g=ready+0x125;
    if(!ciShape(im,g,29,0xa50ce797,CIV_MOVES(gate)) ||
       ciAbs(im,g+2)!=r->counters+19 || ciAbs(im,g+11)!=r->counters+20 ||
       ciAbs(im,g+25)!=r->manager || !ciShape(im,ready+0x1b0,13,0x4c611c6a,0,0))return 0;
    N reset=ciCall(im,g+18);
    if(!ciIn(im->code,reset,0xe5) ||
       !ciShape(im,reset+93,17,0x83872ee3,CIV_MOVES(ai)) ||
       ciAbs(im,reset+100)!=r->manager ||
       !ciShape(im,reset+0xd9,12,0x2fbfb0b1,CIV_MOVES(clear)) ||
       ciAbs(im,reset+0xdb)!=r->counters || ciAbs(im,reset+0xe1)!=r->counters+4)return 0;
    N stamp=ciAbs(im,reset+106);
    if((stamp&3) || !ciIn(im->data,stamp,4))return 0;

    // The session's unicast observer may already belong to Lobby Stability.
    // In that case the virtual dispatch still goes through the loader.
    N direct=ciAbs(im,r->session+0x44),next=ciAbs(im,r->session+0x40);
    if(!ciShape(im,next,80,0x49dec290,0,0))return 0;
    if(!ciWord(im->bytes+r->session+0x44))return 0;
    N broadcast=ciCall(im,r->methods[RecFull]+0x314+148);
    if(!ciShape(im,broadcast,23,0xd32dd99f,0,0))return 0;
    WakeLayout w={0};
    // Ready itself obtains ICvGame. This check is independent of the RNG sender.
    static const unsigned short game[]={1};
    w.game=ciCall(im,ready+0xcc);
    if(!ciShape(im,w.game,46,0xbfc02ab6,CIV_MOVES(game)))return 0;
    w.context=ciAbs(im,w.game+1);
    if((w.context&3) || !ciIn(im->data,w.context,4))return 0;
    for(N p=im->code.start;p<=im->code.end-37;p++){
        N prefix=ciWord(im->bytes+p);
        if(prefix==0x6c8b5551 || prefix==0x530cec83){
            int dx=ciShape(im,p,219,0x038e1d28,CIV_MOVES(tiny));
            if(dx || ciShape(im,p,206,0xbd2c309b,CIV_MOVES(large))){
                if(w.direct || ciCall(im,p+(dx?84:86))!=ciCall(im,r->lookup+(dx?55:59)))return 0;
                w.direct=p;
            }
        }
        if(im->bytes[p]!=0x8b || ciAbs(im,p+2)!=r->manager)continue;
        if(ciShape(im,p,37,0x12d4b8cc,CIV_MOVES(load)) &&
           ciAbs(im,p+28)==r->manager && ciCall(im,p+32)==broadcast){
            if(w.create)return 0;
            w.current=ciCall(im,p+6);w.create=ciCall(im,p+16);
            if(!ciShape(im,w.current,21,0x5f73ca3f,0,0) ||
               !ciShape(im,w.create,33,0xdacbf94e,CIV_MOVES(ctor)) ||
               ciAbs(im,w.create+23)!=r->slots[RecReady]-16)return 0;
            N init=ciCall(im,w.create+5);
            if(!ciShape(im,init,60,0xe149a55e,CIV_MOVES(base)) ||
               !ciIn(im->ro,ciAbs(im,init+16),4))return 0;
        }
        if(ciShape(im,p,23,0xcb5d5156,CIV_MOVES(send))){
            N fn=ciCall(im,p+15);
            if(!ciShape(im,fn,28,0xf742d8b5,0,0))continue;
            if(w.notify)return 0;
            w.notify=fn;
        }
    }
    if(!w.create || !w.notify || !w.direct || (direct<im->data.end && direct!=w.direct))return 0;
    w.aiTurn=stamp;*out=w;return 1;
}
