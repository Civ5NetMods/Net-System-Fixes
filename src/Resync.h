#pragma once
// Civ V BNW 1.0.3.279. Two 4 MiB buffers with a 128-byte header each.
// Offset in the header is payload bytes used, so buffer+used points at
// the most recent record, not the next free one. Only the producer writes.
enum { NSP_RECORD=128, NSP_CAPACITY=0x400000, NSP_STRIDE=NSP_CAPACITY+NSP_RECORD,
       NSP_EPOCH=2*NSP_STRIDE/4, NSP_TIMER=0xab, NSP_MARK=0x544d5231 };
_Static_assert(sizeof(unsigned)==4,"32-bit queue words");
#define NSP_READ(p) __atomic_load_n((p),__ATOMIC_ACQUIRE)
#define NSP_WRITE(p,v) __atomic_store_n((p),(v),__ATOMIC_RELEASE)

static int resyncUpdate(unsigned *queue,unsigned bits){
    unsigned epoch=NSP_READ(queue+NSP_EPOCH);
    unsigned *buffer=queue+(epoch&1)*(NSP_STRIDE/4);
    for(;;){
        unsigned used=NSP_READ(buffer);
        if(used>NSP_CAPACITY || used%NSP_RECORD)return 1;
        unsigned *tail=buffer+used/4;
        if(used && NSP_READ(tail+7)==NSP_MARK && NSP_READ(tail+5)==epoch &&
           NSP_READ(tail+6)==used && NSP_READ(tail)==NSP_RECORD && NSP_READ(tail+1)==NSP_TIMER){
            if(NSP_READ(queue+NSP_EPOCH)!=epoch)return 1;
            if(NSP_READ(buffer)!=used)continue;
            NSP_WRITE(tail+4,bits);
            return 1;
        }
        // Never fall back to the game's unchecked allocation on a full queue.
        if(used>=NSP_CAPACITY || NSP_READ(queue+NSP_EPOCH)!=epoch)return 1;
        unsigned next=used+NSP_RECORD;
        if(!__atomic_compare_exchange_n(buffer,&used,next,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))continue;
        unsigned *record=buffer+next/4;
        NSP_WRITE(record+7,0);
        NSP_WRITE(record,NSP_RECORD);
        NSP_WRITE(record+1,NSP_TIMER);
        NSP_WRITE(record+2,0);
        NSP_WRITE(record+3,0);
        NSP_WRITE(record+4,bits);
        NSP_WRITE(record+5,epoch);
        NSP_WRITE(record+6,next);
        NSP_WRITE(record+7,NSP_MARK);
        return 1;
    }
}
#undef NSP_READ
#undef NSP_WRITE
