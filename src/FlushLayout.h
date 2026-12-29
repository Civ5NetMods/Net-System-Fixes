#pragma once
#include "RecoveryLayout.h"

typedef struct {unsigned pollReturn,update,direct,readyTable;} FlushLayout;

// Follow Flush -> manager.Update(0) -> session.Update(dt). The other slot
// assigns the sequence number, then calls the addressed transport.
static inline int flushLayout(const CivImage *im,const RecoveryLayout *r,FlushLayout *out){
    typedef unsigned N;
    N poll=ciCall(im,r->flush+56),s=r->session;
    if(!ciShape(im,poll,30,0x838fd90f,0,0) || !ciIn(im->ro,s,0x58))return 0;
    N update=ciAbs(im,s+0x54),direct=ciAbs(im,s+0x40);
    if((!ciShape(im,update,98,0xbe33e132,0,0) && !ciShape(im,update,98,0xe011b0a9,0,0)) ||
       !ciShape(im,direct,80,0x49dec290,0,0) ||
       ciSingleSlot(im,update)!=s+0x54 || ciSingleSlot(im,direct)!=s+0x40)return 0;

    // NetNetworkReady (type zero) is unrelated to NetPlayerReady. Require
    // both the exact formatter and a Process method that only returns.
    static const unsigned short moves[]={9,17};
    static const char name[]="NetNetworkReady";
    N table=0;
    for(N v=im->ro.start;v<=im->ro.end-20;v+=4){
        N fmt=ciAbs(im,v+4);
        if(!ciIn(im->code,fmt,27) || ciWord(im->bytes+fmt)!=0x0824448b ||
           !ciShape(im,fmt,27,0xf6296521,CIV_MOVES(moves)))continue;
        N text=ciAbs(im,fmt+9);
        if(!ciIn(im->ro,text,sizeof name))continue;
        N k=0;
        while(k<sizeof name && im->bytes[text+k]==name[k])++k;
        if(k!=sizeof name)continue;
        N proc=ciAbs(im,v+16);
        if(table || !ciIn(im->code,proc,4) || (ciWord(im->bytes+proc)&0xffffff)!=0x4c2)return 0;
        table=v;
    }
    if(!table)return 0;
    *out=(FlushLayout){poll+30,update,direct,table};
    return 1;
}
