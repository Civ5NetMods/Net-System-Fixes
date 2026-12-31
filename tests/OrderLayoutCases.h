#include "../src/OrderLayout.h"
#include "../src/FixLayout.h"
#include "../src/FlushLayout.h"
#include "../src/TurnLayout.h"
#include "../src/JoinLayout.h"
static void layoutCases(const CivImage *im,unsigned *out){
    RecoveryLayout r;
    OrderLayout o;
    JoinLayout j;
    if(joinLayout(im,&j))__builtin_memcpy(out+20,&j,sizeof j);
    if(recoveryLayout(im,&r) && orderLayout(im,&r,&o)){
        out[0]=o.table+16;out[1]=o.slice;out[2]=o.frameSlot;out[3]=o.frame;
        out[4]=o.poll;out[5]=o.count;out[6]=o.mgr;
        FlushLayout guard;
        if(flushLayout(im,&r,&guard))__builtin_memcpy(out+9,&guard,sizeof guard);
        TurnLayout turn;
        if(turnLayout(im,&r,&turn))__builtin_memcpy(out+13,&turn,sizeof turn);
        FrameLayout f;LoadingLayout l;
        if(frameLayout(im,&f) && loadingLayout(im,&f,o.frameSlot,&l)){
            out[7]=l.clockTable;out[8]=l.tick;
        }
    }
}
