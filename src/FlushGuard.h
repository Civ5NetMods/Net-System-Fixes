#pragma once
// During synchronous Flush there is no frame callback. Let the transport
// worker run between polls without skipping any poll or changing any reply.
#ifndef NSF_TEST_CLOCK
WIN void __stdcall Sleep(U);
#else
static U testYields;
#endif
typedef struct {U active,start,polls,paced,lastPoll,passed,last,filtered,warned;} FlushGuard;
static FlushGuard flushGuard;
static FlushLayout flushPath;
static int flushHost(C5MLCall *f){
    U host,n;
    return recHost(&host,&n)==f->self && host==watch.host && n==watch.n;
}
static int flushPending(C5MLCall *f){
    return recEnabled && watch.active && !watch.seen[watch.host] &&
           (U)f->self==recSession && *wordAt(rec.flushCount)<watch.n;
}
static int flushPoll(C5MLCall *f){
    if(GetCurrentThreadId()!=recThread)return 0;
    FlushGuard *g=&flushGuard;
    if(!flushPending(f) || f->caller!=address(flushPath.pollReturn) || f->args[0]){
        if(g->filtered)report("resync local ready duplicates suppressed",g->filtered);
        *g=(FlushGuard){0};
        return 0;
    }
    U now=tickMs();
    if(!g->active){
        if(!flushHost(f))return 0;
        g->active=1;g->start=now;
    }
    // Measure again after a gap or a bounded run of paced polls. Keep
    // duplicate accounting independent of the current polling rate.
    if(g->paced && (now-g->lastPoll>=32 || now-g->start>=250)){
        g->paced=g->polls=0;g->start=now;
    }
    if(!g->paced){
        if(now-g->start>=32){g->start=now;g->polls=0;}
        if(++g->polls<128)return 0;
        g->paced=1;g->start=now;
    }
    if(!flushHost(f)){
        g->paced=g->polls=0;
        return 0;
    }
    g->lastPoll=now;
    if(!g->warned && now-watch.started>=10000){
        g->warned=1;
        report("resync waiting after 10s, flush replies",*wordAt(rec.flushCount));
    }
#ifndef NSF_TEST_CLOCK
    Sleep(1);
#else
    ++testYields;
#endif
    return 0;
}

// Only the local no-op before the session assigns a sequence number.
// A channel is not a player slot, even for the host.
static int flushLocal(C5MLCall *f){
    FlushGuard *g=&flushGuard;
    if(GetCurrentThreadId()!=recThread || !g->active || !flushPending(f))return 0;
    const U *m=(const U *)f->args[0];
    if(((U)m&3) || !recMemory(m,48) || m[0]!=(U)address(flushPath.readyTable) || m[4])return 0;
    U host,n,*session=recHost(&host,&n);
    if(!session || session!=f->self || host!=watch.host || n!=watch.n)return 0;
    typedef U *(__thiscall *Lookup)(U *,U);
    U *local=((Lookup)address(rec.lookup))(session,host);
    if(!recMemory(local,24) || local[5]!=host || local[4]!=f->args[1])return 0;
    U now=tickMs();
    if(g->passed<8 || now-g->last>=250){
        g->last=now;
        if(g->passed<8)++g->passed;
        return 0;
    }
    if(!g->filtered)report("resync local ready burst, turn",recTurn);
    if(g->filtered!=~0u)++g->filtered;
    return 1;
}
