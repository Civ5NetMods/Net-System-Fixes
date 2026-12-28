#pragma once
#include "RecoveryLayout.h"
// Require the same manager, counters and session as the verified resync path.
typedef unsigned U;
typedef struct {U slice,table,count,mgr,active,frame,frameSlot,poll;} OrderLayout;
static int orderSignalPath(const CivImage *i,U s,U v,OrderLayout *d){
    static const unsigned short head[]={8,19,32,48,63,68,74},end[]={2,8,18,24,37};
    static const unsigned short fmt[]={2,9,22,34,42},helper[]={24};
    static const char name[]="NetTurnSlice(m_turnSlice = %d, count=%d / %d)";
    U e=s+774;
    if(!ciIn(i->ro,v,20) || !ciShape(i,s,84,0xc4d70c5e,CIV_MOVES(head)) ||
       !ciShape(i,e,64,0x096259b0,CIV_MOVES(end)))return 0;
    U c=ciAbs(i,s+8),m=ciAbs(i,s+19),n=ciCall(i,s+31),f=ciAbs(i,v+4);
    if(!ciIn(i->data,c-4,36) || !ciIn(i->data,m,4) || ((c|m)&3) ||
       ciAbs(i,s+74)!=c || ciAbs(i,e+8)!=c || ciAbs(i,e+2)!=c-4 || ciAbs(i,e+18)!=c+4 ||
       !ciShape(i,n,56,0xc006e011,CIV_MOVES(helper)) ||
       !ciShape(i,ciCall(i,n+23),4,0xa1975204,0,0) || !ciIn(i->code,f,192))return 0;
    f+=143;
    if(!ciShape(i,f,49,0xe8944967,CIV_MOVES(fmt)) || ciAbs(i,f+2)!=m ||
       ciCall(i,f+8)!=n || ciAbs(i,f+22)!=c)return 0;
    U str=ciAbs(i,f+34);
    if(!ciIn(i->ro,str,sizeof name))return 0;
    for(U k=0;k<sizeof name;k++)if(i->bytes[str+k]!=name[k])return 0;
    d->slice=s;d->table=v;d->count=c;d->mgr=m;d->active=n;
    return 1;
}
static int orderFramePath(const CivImage *i,U f,const OrderLayout *d){
    static const unsigned short tick[]={1,12,20},send[]={1,29,44},item[]={2,16,21,32,45,54,60,65,71};
    if(!ciShape(i,f,27,0x4d555b1a,CIV_MOVES(tick)) || ciAbs(i,f+12)!=d->mgr ||
       !ciShape(i,ciCall(i,f+19),32,0x04afe126,0,0))return 0;
    U s=ciCall(i,f),a=s+167,c=d->count;
    if(!ciShape(i,s,51,0x8e4b5099,CIV_MOVES(send)) || ciAbs(i,s+29)!=d->mgr ||
       ciCall(i,s+43)!=d->active || !ciIn(i->code,s,255) ||
       i->bytes[s+57]!=0x53 || i->bytes[s+58]!=0x8a || i->bytes[s+59]!=0x1d || ciAbs(i,s+60)!=c+5)return 0;
    return ciShape(i,a,86,0xf81563b5,CIV_MOVES(item)) && ciAbs(i,a+2)==c+4 &&
        ciAbs(i,a+71)==c+4 && ciAbs(i,a+21)==c-4 && ciAbs(i,a+32)==d->mgr &&
        ciAbs(i,a+45)==d->table && ciAbs(i,a+65)==c+24 &&
        ciShape(i,ciCall(i,a+53),23,0xd32dd99f,0,0);
}
static int orderLayout(const CivImage *im,const RecoveryLayout *r,OrderLayout *out){
    static const unsigned short update[]={33,69,76,102,107};
    OrderLayout d={0};
    for(U slot=im->ro.start+16;slot<=im->ro.end-4;slot+=4){
        U p=ciAbs(im,slot);
        if(!ciIn(im->code,p,838) || ciWord(im->bytes+p)!=0x00b0ec81)continue;
        OrderLayout candidate={0};
        if(!orderSignalPath(im,p,slot-16,&candidate))continue;
        if(d.slice)return 0;
        d=candidate;
    }
    if(!d.slice || d.count!=r->counters+12 || d.mgr!=r->manager ||
       ciSingleSlot(im,d.slice)!=d.table+16)return 0;
    for(U slot=im->ro.start;slot<=im->ro.end-4;slot+=4){
        U p=ciAbs(im,slot);
        if(!ciIn(im->code,p,27) || im->bytes[p]!=0xe8 || !orderFramePath(im,p,&d))continue;
        if(d.frame)return 0;
        d.frame=p;d.frameSlot=slot;
    }
    if(!d.frame)return 0;
    d.poll=ciCall(im,d.frame+19);
    if(!ciShape(im,d.poll,114,0x045a79b7,CIV_MOVES(update)))return 0;
    for(U i=0;i<sizeof update/sizeof *update;i++)
        if(!ciIn(im->code,ciCall(im,d.poll+update[i]-1),1))return 0;
    *out=d;
    return 1;
}
