#pragma once
#include "RecoveryLayout.h"

typedef struct {unsigned slot,method,factory;} JoinLayout;

// The internet lobby and its base share ConnectionAttempt. Only the internet
// factory's own table may be bound. Normalise relocations, not control flow.
static inline int joinHandler(const CivImage *im,unsigned fn){
    static const unsigned short a[]={17,48,78,111,162,250,278,292,304,326,354,361,433,448,466,494,
        508,522,544,564,602,635,666,680,689,708,759,778,806,814,860,877,918,939,977,987,1020,
        1069,1102,1135,1157,1178,1216,1250,1295,1310,1323,1335};
    static const unsigned short b[]={19,48,80,113,170,258,286,300,312,334,362,369,441,456,474,502,
        516,530,552,572,610,624,655,679,707,721,730,749,804,833,850,896,913,954,975,1013,1023,
        1056,1105,1138,1171,1193,1214,1252,1286,1331,1346,1359,1373,1387};
    const unsigned short *moves;
    unsigned n;
    if(ciShape(im,fn,1355,0xa17579de,CIV_MOVES(a))){moves=a;n=sizeof a/sizeof *a;}
    else if(ciShape(im,fn,1407,0x7e1011a6,CIV_MOVES(b))){moves=b;n=sizeof b/sizeof *b;}
    else return 0;
    for(unsigned i=0;i<n;i++){
        unsigned p=fn+moves[i];
        if(im->bytes[p-1]==0xe8){
            if(!ciIn(im->code,ciCall(im,p-1),1))return 0;
        }else if(!ciIn(i==0 || i==2?im->data:im->ro,ciWord(im->bytes+p)-im->origin,4))return 0;
    }
    return 1;
}
static inline int joinLayout(const CivImage *im,JoinLayout *out){
    static const unsigned short branch[]={11},init[]={21,27};
    JoinLayout found={0};
    for(unsigned p=im->code.start;p+15<=im->code.end;p++){
        if(ciWord(im->bytes+p)!=0x0c2444c7 || !ciShape(im,p,15,0x6db2b90a,CIV_MOVES(branch)))continue;
        unsigned ctor=ciCall(im,p+10);
        if(!ciShape(im,ctor,37,0x369515d8,CIV_MOVES(init)) || !ciIn(im->code,ciCall(im,ctor+20),1))continue;
        unsigned table=ciAbs(im,ctor+27);
        if((table&3) || !ciIn(im->ro,table,32) || found.slot)return 0;
        for(unsigned j=0;j<8;j++)if(!ciIn(im->code,ciAbs(im,table+4*j),1))return 0;
        found=(JoinLayout){table+20,ciAbs(im,table+20),p};
    }
    if(!found.slot || !joinHandler(im,found.method))return 0;
    unsigned matches=0;
    for(unsigned p=im->ro.start+20;p+8<=im->ro.end;p+=4){
        if(p==found.slot || ciAbs(im,p)!=found.method)continue;
        unsigned j=0;
        for(;j<6 && ciAbs(im,p-16+j*4)==ciAbs(im,found.slot-16+j*4);j++){}
        if(j==6)matches++;
    }
    if(matches!=1)return 0;
    *out=found;
    return 1;
}
