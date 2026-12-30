#pragma once
#include "RecoveryLayout.h"

enum { TurnCancel, TurnReady, TurnFinal, TurnKinds };
typedef struct {unsigned table[TurnKinds],handler[TurnKinds],broadcastReturn;} TurnLayout;

// Follow the ordinary end-turn sender to the manager used by the session.
// The separate state replay in a joining room bypasses this wrapper.
static int turnLayout(const CivImage *im,const RecoveryLayout *r,TurnLayout *out){
    typedef unsigned N;
    static const char *const names[]={
        "NetTurnUnready : Turn Complete, %d TurnCompleteStatus: %d/%d",
        "NetTurnComplete : Turn Complete, %d, %d/%d",
        "NetTurnAllComplete : Turn Complete, %d, %d/%d"
    };
    static const unsigned short fmt[]={5,11,26,34},wire[]={10,20};
    static const unsigned short cancel[]={8,20,31},mark[]={5,17,23,32,37,43,52,57};
    static const unsigned short send[]={6,12,22},build[]={12,31},base[]={16};
    TurnLayout d={0};
    N player=ciCall(im,r->methods[RecBarrier]+8),setter[TurnKinds]={0};
    for(N t=im->ro.start;t<=im->ro.end-20;t+=4){
        N f=ciAbs(im,t+4);
        if(!ciIn(im->code,f,45) || ciWord(im->bytes+f)!=0x30718b56 ||
           !ciShape(im,f,45,0xd6ffb3bd,CIV_MOVES(fmt)))continue;
        N str=ciAbs(im,f+26);
        for(N k=0;k<TurnKinds;k++){
            N j=0;
            while(names[k][j] && ciIn(im->ro,str+j,1) && im->bytes[str+j]==names[k][j])j++;
            if(names[k][j] || !ciIn(im->ro,str+j,1) || im->bytes[str+j])continue;
            N h=ciAbs(im,t+16);
            if(d.table[k] || ciSingleSlot(im,h)!=t+16 ||
               !ciShape(im,ciAbs(im,t+8),32,0x50c6a9c4,CIV_MOVES(wire)) ||
               !ciShape(im,ciAbs(im,t+12),32,0x50c6a9c4,CIV_MOVES(wire)))return 0;
            if(k==TurnCancel){
                if(!ciShape(im,h,35,0x95d0d701,CIV_MOVES(cancel)) || ciCall(im,h+7)!=player)return 0;
                setter[k]=ciCall(im,h+19);
            }else{
                if(!ciShape(im,h,64,0xb1c6aeef,CIV_MOVES(mark)) || ciCall(im,h+4)!=player)return 0;
                setter[k]=ciCall(im,h+16);
            }
            d.table[k]=t;d.handler[k]=h;
        }
    }
    for(N k=0;k<TurnKinds;k++)if(!d.table[k] || !ciIn(im->code,setter[k],1))return 0;
    if(setter[TurnReady]!=setter[TurnCancel] ||
       !ciShape(im,setter[TurnReady]+0x94,7,0xd65272ed,0,0) ||
       !ciShape(im,setter[TurnFinal]+0x65,18,0x7826db6c,0,0))return 0;
    N wrapper=ciCall(im,r->methods[RecFull]+0x314+148);
    if(!ciShape(im,wrapper,23,0xd32dd99f,0,0))return 0;
    for(N p=im->code.start;p<=im->code.end-26;p++){
        if(ciWord(im->bytes+p)!=0x244c8d57 || !ciShape(im,p,26,0x22cb57d2,CIV_MOVES(send)) ||
           ciAbs(im,p+12)!=r->manager || ciCall(im,p+21)!=wrapper)continue;
        N ctor=ciCall(im,p+5);
        if(!ciShape(im,ctor,38,0x44600bab,CIV_MOVES(build)) ||
           ciAbs(im,ctor+31)!=d.table[TurnReady] ||
           !ciShape(im,ciCall(im,ctor+11),60,0xe149a55e,CIV_MOVES(base)))continue;
        if(d.broadcastReturn)return 0;
        d.broadcastReturn=wrapper+20;
    }
    if(!d.broadcastReturn)return 0;
    *out=d;
    return 1;
}
