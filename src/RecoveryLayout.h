#pragma once
#include "Civ5Image.h"
enum { RecFull,RecOption,RecReady,RecBarrier,RecDone,RecFrame,RecHooks };
typedef struct {
    unsigned slots[RecHooks],methods[RecHooks];
    unsigned app,manager,session,lookup,counters,turnLock,game,context;
    unsigned descriptor,empty,release,create,dispose,send;
} RecoveryLayout;

static inline int recoveryLayout(const CivImage *im,RecoveryLayout *out){
    typedef unsigned N;
    static const unsigned short full[]={1,54,158},init[]={2,31,40,53,59,68,87};
    static const unsigned short host[]={6,47,54,64,72,78,111,133,139,149,155,160,169,181};
    static const unsigned short opt[]={11},ready[]={2,11},bar[]={9,23,32,38,44,51,57};
    static const unsigned short done[]={9,23,32,38,44,51,57,68,78};
    static const unsigned short frame[]={7,51,82,96,114,124},tail[]={2,15};
    static const unsigned short rng[]={2,8,19,42,49,55,61,68,74,80,90},site[]={8,26,32,42};
    static const unsigned short ctor[]={12,28,62,73,90,101,111,124,141,150,170,224,233,246};
    static const unsigned short dispose[]={15,40,59},save[]={6,13},game[]={1},blank[]={37};
    static const unsigned short lookupA[]={56},lookupB[]={60};
    RecoveryLayout x={0};
    for(N k=im->ro.start;k<=im->ro.end-4;k+=4){
        N m=ciAbs(im,k);
        if(!ciIn(im->code,m,4))continue;
        N h=ciWord(im->bytes+m),id=RecHooks;
        if((h&255)==0xa1 && ciShape(im,m,164,0xd932d74a,CIV_MOVES(full)))id=RecFull;
        if(h==0x8d575651 && ciShape(im,m,81,0xb5c455c0,CIV_MOVES(opt)))id=RecOption;
        if((h&65535)==0x05ff && ciShape(im,m,46,0xf32293d7,CIV_MOVES(ready)))id=RecReady;
        if(h==0x831c498b && ciShape(im,m,67,0xcf98df47,CIV_MOVES(bar)))id=RecBarrier;
        if(h==0x831c498b && ciShape(im,m,88,0xde666309,CIV_MOVES(done)))id=RecDone;
        if(h==0x5368ec83 && ciShape(im,m,140,0x321e1b4a,CIV_MOVES(frame)) &&
           ciShape(im,m+0x5d0,34,0x469edf08,CIV_MOVES(tail)))id=RecFrame;
        if(id!=RecHooks){
            if(x.slots[id] || !ciIn(im->ro,k-16,20))return 0;
            x.slots[id]=k;x.methods[id]=m;
        }
        // Identify the network session independently of any add-on wrapping its update.
        if(h==0x8bf18b56 && ciIn(im->ro,k-0x8c,0x128) &&
           ciShape(im,m,44,0x79a3e332,0,0) && ciShape(im,ciAbs(im,k+4),44,0xf14b3a06,0,0)){
            if(x.session)return 0;
            x.session=k-0x8c;x.lookup=ciAbs(im,k+8);
        }
    }
    for(N i=0;i<RecHooks;i++)if(!x.slots[i])return 0;
    if(!x.session || (!ciShape(im,x.lookup,80,0xe9a9a4f9,CIV_MOVES(lookupA)) &&
                      !ciShape(im,x.lookup,86,0xa045809b,CIV_MOVES(lookupB))))return 0;
    const N *m=x.methods;
    N f=m[RecFull],reset=f+0x15f,h=f+0x314,b=m[RecBarrier],d=m[RecDone],r=m[RecReady];
    if(!ciShape(im,reset,91,0x41bdbda8,CIV_MOVES(init)) ||
       !ciShape(im,h,206,0x83c9e937,CIV_MOVES(host)))return 0;
    x.app=ciAbs(im,f+1);x.manager=ciAbs(im,reset+2);x.turnLock=ciAbs(im,h+64);
    x.counters=ciAbs(im,b+44);
    if((x.app|x.manager|x.turnLock|x.counters)&3 || !ciIn(im->data,x.app,4) ||
       !ciIn(im->data,x.manager,4) || !ciIn(im->data,x.turnLock,4) || !ciIn(im->data,x.counters,44) ||
       ciAbs(im,h+72)!=x.app || ciAbs(im,h+78)!=x.turnLock || ciAbs(im,m[RecFrame]+51)!=x.app ||
       ciAbs(im,h+47)!=x.manager || ciAbs(im,h+139)!=x.manager || ciAbs(im,h+155)!=x.manager ||
       ciAbs(im,b+38)!=x.manager || ciAbs(im,d+38)!=x.manager || ciCall(im,b+50)!=ciCall(im,d+50) ||
       ciAbs(im,b+57)!=x.counters || ciAbs(im,d+44)!=x.counters+24 || ciAbs(im,d+57)!=x.counters+24 ||
       ciAbs(im,r+2)!=x.counters+40 || ciAbs(im,r+11)!=x.counters+19 ||
       ciAbs(im,reset+31)!=x.counters+40 || ciAbs(im,reset+53)!=x.counters+23)return 0;
    const N returns[]={0x3df,78,0x27e,0x187,0xfd,0x5ef};
    for(N i=0;i<RecHooks;i++){
        N p=m[i]+returns[i];
        if(!ciIn(im->code,p,4) || (ciWord(im->bytes+p)&0xffffff)!=0x4c2)return 0;
    }
    // The full response and the normal empty request must use the same class,
    // broadcaster and manager. Require both call sites before using either.
    N t=0;
    for(N i=im->code.start;i<=im->code.end-46;i++){
        if(im->bytes[i]!=0x8d || ciWord(im->bytes+i)!=0xe4248c8d ||
           !ciShape(im,i,46,0x6c4ad034,CIV_MOVES(site)))continue;
        if(t)return 0;
        t=i;
    }
    N g=t-0x15b;
    if(!t || !ciShape(im,g,95,0x649e6686,CIV_MOVES(rng)) ||
       ciAbs(im,g+2)!=x.manager || ciAbs(im,g+8)!=x.counters+4 ||
       ciAbs(im,g+49)!=x.counters+23 || ciAbs(im,g+74)!=x.counters+4 ||
       ciAbs(im,t+32)!=x.manager || ciCall(im,g+67)!=ciCall(im,b+50))return 0;
    x.game=ciCall(im,h+5);x.create=ciCall(im,h+132);x.send=ciCall(im,h+148);
    x.dispose=ciCall(im,h+168);
    N copy=ciCall(im,h+110),empty=ciCall(im,t+7);
    x.empty=empty;x.release=ciCall(im,h+180);
    if(ciCall(im,t+25)!=x.create || ciCall(im,t+41)!=x.send ||
       !ciShape(im,copy,21,0xca5d008b,CIV_MOVES(save)) ||
       !ciShape(im,empty,48,0xdf246015,CIV_MOVES(blank)) ||
       !ciShape(im,x.release,111,0x58996eff,0,0) ||
       !ciShape(im,x.game,46,0xbfc02ab6,CIV_MOVES(game)) ||
       !ciShape(im,x.create,262,0x5dc08331,CIV_MOVES(ctor)) ||
       ciAbs(im,x.create+28)!=x.slots[RecFull]-16 ||
       !ciShape(im,x.dispose,65,0xc0844717,CIV_MOVES(dispose)) ||
       ciCall(im,x.dispose+14)!=ciCall(im,x.dispose+39) ||
       !ciShape(im,x.send,23,0xd32dd99f,0,0))return 0;
    x.context=ciAbs(im,x.game+1);x.descriptor=ciAbs(im,copy+6);
    if((x.context|x.descriptor)&3 || !ciIn(im->data,x.context,4) ||
       !ciIn(im->data,x.descriptor,0x218) || !ciIn(im->ro,ciAbs(im,x.dispose+59),4))return 0;
    for(N i=0;i<sizeof ctor/sizeof *ctor;i++){
        if(ctor[i]!=28 && !ciIn(im->code,ciCall(im,x.create+ctor[i]-1),1))return 0;
    }
    *out=x;
    return 1;
}
