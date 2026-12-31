const path=require('node:path');
const assert=require('node:assert/strict');
const fs=require('node:fs');
const override=process.argv[3];
const original=override && /\.dll$/i.test(override)?override:null;
const loader=(override && !original)?override:['Net-Mod-Loader','civ5-mod-loader']
    .map(name=>path.resolve(__dirname,'../..',name)).find(dir=>fs.existsSync(path.join(dir,'tests/LayoutDriver.cjs')));
assert(loader,'Pass the loader source directory after the game directory');
const {view,flip,driver}=require(path.resolve(loader,'tests/LayoutDriver.cjs'));
const check=driver(__dirname);
// The timer and recovery fixtures already use the full 40-word result.
const orderDir=path.resolve(__dirname,'../out/order-profiles');
fs.mkdirSync(orderDir,{recursive:true});
fs.writeFileSync(path.join(orderDir,'LayoutCases.h'),'#include "../../tests/OrderLayoutCases.h"\n');
const orderCheck=driver(orderDir);
const game=process.argv[2];
const frame=[0x531204,0xd0a20,0x739238,0x286d2a0,0x541518,0x2861084,0x5783504,0x578350c,0x73a2e0,0x73a2d8,
    0x73a2dc,0x2485320,0x2485324,0x2485330,0xc9c60,0x2485380,0xcde50,0x2485600,0xced50,0x2484880,0xcda10,0xc7710,0x100380,0x1483800];
for(const [name,slot,method,queues,reserve] of [
    ['CivilizationV.exe',0x561bf8,0x2a3420,0x1483800,0x298970],
    ['CivilizationV_DX11.exe',0x56f3a0,0x273890,0x1493980,0x268c10],
    ['CivilizationV_Tablet.exe',0x571478,0x274350,0x1496980,null]]){
    const file=path.join(game,name),b=view(file),result=check(b);
    const order=orderCheck(b);
    const [entry,methodJoin,factory]=order.slice(20,23);
    assert.deepEqual([entry,methodJoin],{
        'CivilizationV.exe':[0x5b42a4,0x4e390],
        'CivilizationV_DX11.exe':[0x5c1a6c,0x37810],
        'CivilizationV_Tablet.exe':[0x5c3b84,0x379d0]
    }[name]);
    const ctorJoin=factory+15+b.readInt32LE(factory+11);
    const noJoin=order.map((x,i)=>i>=20&&i<23?0:x);
    for(const pos of [factory,ctorJoin,entry,methodJoin,methodJoin+200])
        assert.deepEqual(orderCheck(flip(b,pos)),noJoin);
    const duplicateJoin=Buffer.from(b);
    b.copy(duplicateJoin,factory+32,factory,factory+15);
    duplicateJoin.writeInt32LE(ctorJoin-(factory+32+15),factory+32+11);
    assert.equal(orderCheck(duplicateJoin)[20],0);
    console.log('PASS',name,'internet join, damaged method, ambiguous factory');
    const turn=order.slice(13,20);
    assert(turn.every(Boolean),name+' turn readiness');
    const noTurn=order.map((x,i)=>i>=13 && i<20?0:x);
    assert.equal(orderCheck(flip(b,turn[6]-2))[19],0); // shared broadcast wrapper
    for(const pos of [...turn.slice(0,3).map(t=>t+16),...turn.slice(3,6)])
        assert.deepEqual(orderCheck(flip(b,pos)),noTurn,pos.toString(16));
    const ambiguousTurn=Buffer.from(b);
    b.copy(ambiguousTurn,turn[0],turn[0]+16,turn[0]+20);
    assert.deepEqual(orderCheck(ambiguousTurn),noTurn);
    console.log('PASS',name,'turn readiness, independent fallback and ambiguity');
    assert(order.slice(0,7).every(Boolean),name+' ordered recovery paths');
    assert.deepEqual(orderCheck(view(file,4096)),order.map(x=>x?x+4096:0));
    for(const pos of order.slice(0,5))assert.equal(orderCheck(flip(b,pos))[0],0,pos.toString(16));
    const duplicateFrame=Buffer.from(b);
    b.copy(duplicateFrame,order[2]+4,order[2],order[2]+4);
    assert.equal(orderCheck(duplicateFrame)[0],0);
    console.log('PASS',name,'ordered signals, frame, poll, relocation and ambiguity');
    const controls={
        'CivilizationV.exe':[0x5b3144,0x5b2ba4,0x5b26a4,0x5b2690,0x5b27bc,0x541524,0x2853b84,0x408ca0],
        'CivilizationV_DX11.exe':[0x5c090c,0x5c02e0,0x5c07b8,0x5c07a4,0x5bfef8,0x54e85c,0x2863de4,0x3d9a70],
        'CivilizationV_Tablet.exe':[0x5c2a24,0x5c23a8,0x5c2880,0x5c286c,0x5c1fc0,0x550934,0x2866dec,0x3db6c0]
    }[name];
    assert.deepEqual(result.slice(32),controls);
    const [ctor,load,notify,direct,table]={
        'CivilizationV.exe':[0x3edd30,0x103d42,0x402290,0x5c090,0x606b38],
        'CivilizationV_DX11.exe':[0x3c2390,0xd2db2,0x3d3060,0x459f0,0x619f40],
        'CivilizationV_Tablet.exe':[0x3c3fd0,0xd2ca2,0x3d4cd0,0x455e0,0x61c0b0]
    }[name];
    const ready=b.readUInt32LE(result[34])-0x400000;
    const reset=ready+0x13c+b.readInt32LE(ready+0x138);
    const [send,build,player,receive,rng,aiTable,ack]={
        'CivilizationV.exe':[0x2faaf0,0x3ee490,0x4004a0,0x3fff00,0x3ffb80,0x5b27c0,0x3fa490],
        'CivilizationV_DX11.exe':[0x2cbff0,0x3bf1f0,0x3d1280,0x3d0ce0,0x3d0960,0x5bfefc,0x3cb2b0],
        'CivilizationV_Tablet.exe':[0x2cd8e0,0x3c0e30,0x3d2ed0,0x3d2930,0x3d25b0,0x5c1fc4,0x3ccf00]
    }[name];
    assert.equal(result[3],send);
    const noRng=result.map((x,i)=>i===3?0:x);
    for(const i of [send+11,send+67,build+30,receive+23,receive+108,player+10,rng+0x124+15,ack+11,ack+66,reset+0x76,
                    aiTable+16,table+0x4c,b.readUInt32LE(table+0x4c)-0x400000+6])
        assert.deepEqual(check(flip(b,i)),noRng,i.toString(16));
    const doubleReceive=Buffer.from(b),site=direct+0x4000;
    b.copy(doubleReceive,site,receive,receive+118);
    doubleReceive.writeInt32LE(rng-site-118,site+114);
    assert.deepEqual(check(doubleReceive),noRng);
    const subscribed=Buffer.from(b);
    subscribed.writeUInt32LE(0x71000000,aiTable+16);
    subscribed.writeUInt32LE(0x71000010,table+0x4c);
    assert.deepEqual(check(subscribed),result);
    console.log('PASS',name,'RNG retry, AI observer, per-seat flags, ambiguity and isolated failures');
    const onlyWake=v=>assert.deepEqual(check(v),[...noRng.slice(0,39),0]);
    const gameRef=ready+0xd1+b.readInt32LE(ready+0xcd);
    onlyWake(flip(b,gameRef+1));
    onlyWake(flip(b,gameRef+8));
    for(const i of [ctor+23,ctor+6,load+7,load+33,notify+14,direct+6,table+0x44,
                    ready+0x138,reset+106,reset+0xdb])onlyWake(flip(b,i));
    const duplicateDirect=Buffer.from(b);
    b.copy(duplicateDirect,direct+0x4000,direct,direct+(slot===0x561bf8?219:206));
    onlyWake(duplicateDirect);
    const managed=Buffer.from(b);
    managed.writeUInt32LE(0x71000000,table+0x44);
    assert.deepEqual(check(managed),result);
    onlyWake(flip(managed,direct+6));
    console.log('PASS',name,'isolated readiness retry, constructor, session, observer, ambiguity and counters');
    const force=b.readUInt32LE(result[32])-0x400000;
    const flush=result[39], init=flush+17+b.readInt32LE(flush+13),test=flush+42+b.readInt32LE(flush+38);
    const [pollEnd,sessionUpdate,channel,noop]=order.slice(9,13);
    const targetAt=p=>b.readUInt32LE(p)-0x400000;
    assert.ok(noop && pollEnd && sessionUpdate && channel);
    assert.equal(pollEnd,order[4]+30);
    assert.equal(channel,targetAt(table+0x40));
    assert.equal(sessionUpdate,targetAt(table+0x54));
    const noGuard=order.map((x,i)=>i>=9 && i<13?0:x);
    for(const pos of [channel+48,sessionUpdate+31,targetAt(noop+16),targetAt(noop+4)+8,targetAt(targetAt(noop+4)+9)])
        assert.deepEqual(orderCheck(flip(b,pos)),noGuard);
    const duplicateNoop=Buffer.from(b);
    b.copy(duplicateNoop,noop+0x1000,noop,noop+20);
    assert.deepEqual(orderCheck(duplicateNoop),noGuard);
    console.log('PASS',name,'Flush poll, sequence assignment and unique empty NetworkReady handler');
    for(const i of [force+0x314+160,force+0x15f+31,result[34],flush+3,flush+62,init+24,test+17,test+9]){
        const changed=check(flip(b,i));
        assert.equal(changed[32],0);assert.deepEqual(changed.slice(0,32),noRng.slice(0,32));
    }
    const dupe=Buffer.from(b);
    b.copy(dupe,result[33]+4,result[33],result[33]+4);
    assert.equal(check(dupe)[32],0);
    console.log('PASS',name,'host resync diagnostics, shared paths, changed calls, counters, duplicate handler');
    assert.deepEqual(result.slice(0,3),[slot,method,queues]);
    if(name=='CivilizationV.exe'){
        assert.deepEqual(order.slice(7,9),[0x6029a0,0x4d4210]);
        const noLoad=order.map((x,i)=>i===7||i===8?0:x);
        for(const pos of [0x100414,0x10040f+1,0xc4b82,0x4d5427,0x6029a8,0x4d426e])
            assert.deepEqual(orderCheck(flip(b,pos)),noLoad,pos.toString(16));
        const duplicateClock=Buffer.from(b);
        b.copy(duplicateClock,0x1800,0xc4b71,0xc4b71+30);
        duplicateClock.writeInt32LE(0x4d53e0-(0x1800+11),0x1800+7);
        assert.deepEqual(orderCheck(duplicateClock),noLoad);
        console.log('PASS DX9 resync clock, network path, damaged and duplicate bindings');
        assert.deepEqual(result.slice(4,4+frame.length),frame);
        assert.deepEqual(result.slice(28,32),[0x541f1c,0x104880,0x28491dc,0x2b09f0]);
        for(const i of [0xd0c23,0xd0c23+37,0x104880,0x104880+15,0x104750+2,0x2b09f0+187,0x2b09f0+469]){
            const changed=check(flip(b,i));
            assert.equal(changed[28],0);
            assert.deepEqual(changed.slice(0,28),result.slice(0,28));
        }
        const ambiguous=Buffer.from(b);
        b.copy(ambiguous,0x541f30,0x541f28,0x541f2c);
        assert.equal(check(ambiguous)[28],0);
        for(const i of [0xd0a58,0x449fc0,0x100380,0xc7710,0x531204]){
            const changed=check(flip(b,i));
            assert.equal(changed[4],0);assert.equal(changed[0],slot);
        }
    }else assert.equal(result[4],0);
    assert.deepEqual(check(flip(b,0x1900)),result);
    assert.deepEqual(check(view(file,4096)),result.map(x=>x?x+4096:0));
    const update=method+8+b.readInt32LE(method+4);
    const producer=update+5+b.readInt32LE(update+1);
    if(reserve)assert.equal(producer,reserve);
    for(const i of [slot,method,producer+68,producer+13]){
        const changed=check(flip(b,i));
        assert.equal(changed[0],0);assert.equal(changed[4],result[4]);
    }
    const duplicate=Buffer.from(b);b.copy(duplicate,slot+4,slot,slot+4);
    assert.equal(check(duplicate)[0],0);
    console.log('PASS',name,'timer, frame, lobby, unrelated edits, relocation, ambiguity and independent failures');
}
const core=original || path.join(game,'Assets/DLC/Expansion2/CvGameCore_Expansion2.dll');
assert.equal(check(view(core))[3],0xd57b8);
assert.equal(check(view(core,4096))[3],0xd67b8);
assert.equal(check(flip(view(core),0xd57b6))[3],0);
console.log('PASS moved and changed GameCore timer caller');
