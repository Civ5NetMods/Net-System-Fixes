#pragma once
#include "WakeLayout.h"

// Verify only the additional paths needed for the post-barrier case.
// The game's own SendAICivsProcessed derives both fields from ICvGame.
typedef struct {unsigned send,game,context,players,broadcast,handler,ack;} RngLayout;
static inline int rngLayout(const CivImage *im,const RecoveryLayout *r,const WakeLayout *w,RngLayout *out){
    typedef unsigned N;
    static const unsigned short ix[]={10},receive[]={11,23,33,108,114},clear[]={4,15,27,33};
    static const unsigned short send[]={11,67,78,83,92},game[]={1},ctor[]={9,30},base[]={2};
    static const unsigned short fmt[]={9,15,31,39},ai[]={11,52,66,71},stamp[]={10,15},reset[]={2,8};
    static const unsigned short room[]={12};
    N b=r->methods[RecBarrier],player=ciCall(im,b+8),clearAll=r->rng+0x124;
    N init=ciCall(im,r->methods[RecReady]+0x137);
    if(!ciShape(im,player,15,0x15a38aec,CIV_MOVES(ix)) ||
       !ciShape(im,clearAll,37,0x1aabc4fd,CIV_MOVES(clear)) ||
       ciCall(im,clearAll+3)!=player || ciAbs(im,clearAll+27)!=r->manager ||
       ciAbs(im,clearAll+33)!=r->counters+4 ||
       !ciShape(im,ciCall(im,init+80),10,0x1347f37b,0,0) ||
       !ciShape(im,ciCall(im,init+88),10,0x081709de,0,0) ||
       !ciShape(im,init+0x6e,12,0x6bc24dbc,CIV_MOVES(reset)) ||
       ciAbs(im,init+0x76)!=r->counters+32)return 0;
    N setter=ciCall(im,clearAll+14);
    if(!ciShape(im,setter,10,0x397b1554,0,0))return 0;
    RngLayout x={0};
    x.players=ciAbs(im,player+10);
    if((x.players&3) || !ciIn(im->data,x.players,64*24))return 0;
    N rx=0,ack=0;
    for(N k=im->code.start;k<=im->code.end-4;k++){
        N prefix=ciWord(im->bytes+k);
        if(prefix==0x83ec8b55 && (ciShape(im,k,60,0x39785980,CIV_MOVES(room)) ||
           ciShape(im,k,60,0xb0be76bc,CIV_MOVES(room)))){
            if(x.broadcast || !ciIn(im->code,ciCall(im,k+11),1))return 0;
            x.broadcast=k;
        }
        if(prefix==0x8b565351 && ciShape(im,k,118,0xf303fba8,CIV_MOVES(receive)) &&
           ciCall(im,k+113)==r->rng){
            // Slot flag, mismatch flag and shared count are independent.
            if(rx || ciCall(im,k+10)!=player || ciCall(im,k+22)!=setter ||
               ciAbs(im,k+108)!=r->counters+32 || ciCall(im,k+32)!=ciCall(im,b+0x57))return 0;
            rx=k;
        }
        if(prefix==0x448d5651 && ciShape(im,k,93,0x822fca18,CIV_MOVES(ai)) &&
           ciCall(im,k+51)==player && ciShape(im,ciCall(im,k+65),10,0xa135b246,0,0)){
            if(ack)return 0;
            N mark=ciCall(im,k+70);
            if(!ciIn(im->code,mark,73) || !ciShape(im,mark+54,19,0x8134063a,CIV_MOVES(stamp)) ||
               ciAbs(im,mark+64)!=r->manager || ciAbs(im,mark+69)!=w->aiTurn)return 0;
            ack=k;
        }
        if(prefix==0x563cec83 && ciShape(im,k,110,0x2d6337e2,CIV_MOVES(send)) &&
           ciAbs(im,k+78)==r->manager){
            if(x.send || !ciSingleSlot(im,k) || ciCall(im,k+82)!=ciCall(im,r->methods[RecFull]+0x314+148))return 0;
            x.send=k;
        }
    }
    if(!rx || !ack || !x.send || !x.broadcast)return 0;
    x.game=ciCall(im,x.send+10);
    if(!ciShape(im,x.game,46,0xbfc02ab6,CIV_MOVES(game)) || ciCall(im,ack+10)!=x.game ||
       ciCall(im,r->methods[RecReady]+0xcc)!=x.game)return 0;
    x.context=ciAbs(im,x.game+1);
    if((x.context&3) || !ciIn(im->data,x.context,4))return 0;
    N build=ciCall(im,x.send+66),release=ciCall(im,x.send+91),header=ciCall(im,w->create+5);
    if(!ciShape(im,build,43,0x5d57de20,CIV_MOVES(ctor)) || ciCall(im,build+8)!=header ||
       !ciShape(im,release,7,0xc7f94652,CIV_MOVES(base)) || ciAbs(im,release+2)!=ciAbs(im,header+16))return 0;
    N vt=ciAbs(im,build+30);
    if((vt&3) || !ciIn(im->ro,vt,20))return 0;
    N format=ciAbs(im,vt+4);
    if(!ciShape(im,format,51,0x720b7ebe,CIV_MOVES(fmt)))return 0;
    static const char name[]="NetAICivsProcessed, %d, Game Turn %i, %d/%d";
    N text=ciAbs(im,format+31);
    if(!ciIn(im->ro,text,sizeof name))return 0;
    for(N i=0;i<sizeof name;i++)if(im->bytes[text+i]!=name[i])return 0;
    // Lobby and turn modules can already own these two dispatch slots.
    // Validate any external bridges against the loaded catalog at runtime.
    x.handler=vt+16;x.ack=ack;
    N handler=ciAbs(im,x.handler),broadcast=ciAbs(im,r->session+0x4c);
    if(!ciWord(im->bytes+x.handler) || (handler<im->data.end && handler!=ack) ||
       !ciWord(im->bytes+r->session+0x4c) || (broadcast<im->data.end && broadcast!=x.broadcast))return 0;
    *out=x;return 1;
}
