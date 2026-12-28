#include "../src/OrderLayout.h"
#include "../src/FixLayout.h"
static void layoutCases(const CivImage *im,unsigned *out){
    RecoveryLayout r;
    OrderLayout o;
    if(recoveryLayout(im,&r) && orderLayout(im,&r,&o)){
        out[0]=o.table+16;out[1]=o.slice;out[2]=o.frameSlot;out[3]=o.frame;
        out[4]=o.poll;out[5]=o.count;out[6]=o.mgr;
        FrameLayout f;LoadingLayout l;
        if(frameLayout(im,&f) && loadingLayout(im,&f,o.frameSlot,&l)){
            out[7]=l.clockTable;out[8]=l.tick;
        }
    }
}
