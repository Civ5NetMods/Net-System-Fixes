'use strict';
// Counter model, not an engine or transport emulator. Each sender has a FIFO
// link to each recipient. The host sees only its own arrivals. The simulated
// clients reset on receipt of Ready. No commands or GameCore simulated here.
const assert=require('node:assert/strict');
const median=a=>a.slice().sort((x,y)=>x-y)[Math.floor((a.length-1)/2)];
function trial(seed,mode,jitter,scenario=0){
    const rand=n=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)>>>8)%n;
    const route=[0,34,17,32,22];
    const links=route.map((x,i)=>route.map((y,j)=>i===j?0:i*j?10+rand(60):x+y));
    const peers=route.map((_,i)=>({i,num:0,emit:true,dt:i?4+rand(18):4,next:0,inbox:[],reset:false,group:[],clean:0}));
    for(const p of peers)p.next=rand(p.dt);
    const tt=1300+rand(200);
    let old=0,lost=0,localOld=0,localLost=0,begin=0,paused=false,quiet=0,anchor;
    let exact=0,groups=0,miss=0,complete=0,last=0;
    function send(p,i,kind,t){
        const a=peers[i].inbox;
        const d=(p.i===i||!jitter)?0:((Math.imul((seed ^ (p.num*15+p.i*3+i)),0x91524151)>>>17)%jitter);
        const at=Math.max(t+links[p.i][i]+d,a.findLast(v=>v.src===p.i)?.at||0);
        const k=a.findIndex(v=>v.at>at);
        a.splice(k<0?a.length:k,0,{at,kind,src:p.i,num:p.num});
    }
    function reset(p){p.reset=p.emit=true;p.num=0;p.group=[];}
    const drain=mode.startsWith('drain');
    const gap={stock:110,fast:8,reverse:-110,together:0,drain110:110,drain8:8,drain:0,ideal:0,drainWait:110}[mode];
    const timeout=Number(process.argv[2]||1000);
    assert.ok(timeout>=125 && timeout<=2000);
    assert.ok(Number.isInteger(gap));
    // Align the attempt to the model host's polling interval.
    const host=peers[0];
    const attempt=tt+(host.next-tt%4+4)%4;
    let hostAt,guestsAt;
    for(let t=0;t<=attempt+60000;t++){
        if(t===attempt){
            anchor=host.clean>=5;
            if(!anchor)return {anchor:false};
            paused=drain;
            if(!drain)begin=t;
        }
        if(paused && !begin && t<=attempt+timeout && t===host.next && host.emit && host.group.length===4 &&
           new Set(host.group.map(m=>m.src)).size===4 &&
           host.group.every(m=>m.src && m.num===host.num) && t-quiet>=125)begin=t;
        if(!begin && t>attempt+timeout)return {cancel:true,anchor};
        if(mode==='ideal' && t===attempt){
            // Independent control: all nodes start clean at the same instant.
            for(const p of peers){p.inbox=[];reset(p)}
            hostAt=guestsAt=t;
        }else if(begin){
            // Positive gap reproduces a host allowed to send before the guests
            // have received Ready. In the zero-gap cases Ready goes first.
            if(t===begin+Math.max(0,-gap)){reset(host);hostAt=t;paused=mode==='drainWait'}
            if(t===begin+Math.max(0,gap)){
                for(let i=1;i<5;i++)send(host,i,'ready',t);
                guestsAt=t;
                if(mode==='drainWait')paused=false;
            }
        }
        for(const p of peers){
            if(t!==p.next)continue;
            p.next+=p.dt;
            // A busy guest stops polling for 407 ms near the boundary and
            // again later. All messages are delivered, including the backlog.
            if(scenario===1&&p.i===1&&(t-p.dt<attempt+10&&t>=attempt+10 ||
               (p.reset && p.num===60 && !p.paused))){
                if(p.reset)p.paused=true;
                p.next+=407;
                continue;
            }
            if(p.emit && (p.i||!paused)){
                const omit=scenario===2&&p.reset&&((p.i===4&&[8,9,180].includes(p.num))||(p.i===1&&p.num===60));
                for(let j=0;j<5;j++)if(!omit||j===p.i)send(p,j,p.reset?'new':'old',t);
                p.emit=false;
            }
            while(p.inbox.length && p.inbox[0].at<=t){
                const m=p.inbox.shift();
                if(m.kind==='ready'){reset(p);continue}
                if(!p.i)quiet=t;
                if(p.reset&&m.kind==='old'){old++;if(!p.i)localOld++}
                if(!p.reset&&m.kind==='new'){lost++;if(!p.i)localLost++}
                p.group.push(m);
                if(p.group.length!==5)continue;
                const unique=new Set(p.group.map(m=>m.src)).size===5;
                const equal=unique && p.group.every(m=>m.num===p.num);
                p.clean=equal?p.clean+1:0;
                if(!p.i&&p.reset&&p.num>=190){
                    groups++;
                    if(equal)exact++;
                    if(unique&&p.group.every(m=>m.num===p.num-Number(!!m.src)))miss++;
                    if(groups===1)last=t;
                    if(groups===41)complete=t;
                }
                p.num++;p.emit=true;p.group=[];
            }
        }
        if(complete || (begin && t-quiet>2000))break;
    }
    assert.ok(guestsAt && hostAt);
    return {anchor,localOld,localLost,old,lost,clean:!old&&!lost,all:groups===41&&exact===groups,
        slow:groups===41&&miss>=.9*groups,ms:complete?(complete-last)/40:0,delay:begin-attempt,stopped:!complete};
}
function sweep(jitter,scenario){
    const result=[];
    const modes=scenario?['stock','ideal','drainWait','drain']:
        ['stock','fast','reverse','together','drain110','drain8','ideal','drainWait','drain'];
    for(const mode of modes){
        const all=Array.from({length:256},(_,i)=>trial(i+1,mode,jitter,scenario)).filter(v=>v.anchor);
        const b=all.filter(v=>!v.cancel);
        const n=k=>b.filter(v=>v[k]).length;
        const row=[mode,all.length,b.length,median(b.map(x=>x.delay)),...['localOld','localLost','clean','all','slow','stopped'].map(n),
            median(b.filter(x=>!x.stopped).map(x=>x.ms))??"-"];
        result.push(row);
        console.log(jitter,scenario,...row);
    }
    return result;
}
console.log('jitter scenario mode eligible reset pauseMs oldHost newLostHost cleanAll exactHost minusOne incomplete msPerStep');
// Scenario 2 deliberately withholds four remote broadcasts, even on a
// clean counter. Missing numbers in a trace don't establish packet loss.
for(const jitter of [0,20,60])for(const scenario of [0,1,2]){
    const results=sweep(jitter,scenario);
    if(!jitter&&!scenario){
        for(const clean of results.filter(r=>['drainWait','drain','ideal'].includes(r[0]))){
            assert.equal(clean[6],256);
            assert.equal(clean[7],256);
            assert.equal(clean[9],0);
        }
        assert.ok(results[0][4] && results[2][5]);
    }
    if(!jitter&&scenario===2)assert.ok(results.slice(1).every(row=>row[9]>0));
}
