// Synthetic SDK for lifetime and queue-policy tests. Real discovery is
// exercised separately by Profiles.cjs against data-only game images.
#include "../src/FixLayout.h"
static int fixtureImage(CivImage *im,const void *base){
    im->bytes=base;return base!=0;
}
static int fixtureTimer(const CivImage *im,TimerLayout *t){
    int dx9=im->bytes[0]==9 || im->bytes[0]==8;
    *t=(TimerLayout){dx9?0x561bf8:0x56f3a0,dx9?0x2a3420:0x273890,dx9?0x1483800:0x1493980};
    return dx9 || im->bytes[0]==11;
}
static int fixtureFrame(const CivImage *im,FrameLayout *f){
    f->FrameSlot=0x531204;f->FrameMethod=0xd0a20;f->queues=0x1483800;
    return im->bytes[0]==9 || im->bytes[0]==8 || im->bytes[0]==1;
}
static int fixtureLobby(const CivImage *im,const FrameLayout *f,LobbyLayout *l){
    if(!f->FrameSlot || im->bytes[0]!=9)return 0;
    l->Menu=0x541f1c;
    return 1;
}
static unsigned fixtureCaller(const CivImage *im){return im->bytes?0xd57b8:0;}
#define ciLoaded fixtureImage
#define timerLayout fixtureTimer
#define timerCaller fixtureCaller
#define frameLayout fixtureFrame
#define lobbyLayout fixtureLobby
static unsigned clockValue;
#define NSF_TEST_CLOCK clockValue
#include "../src/Module.c"
#include "RecoveryCases.h"
