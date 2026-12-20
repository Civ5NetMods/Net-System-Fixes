// Read-only PE checks, including the actual instructions that choose the queue.
const fs=require('node:fs');
const path=require('node:path');
const assert=require('node:assert/strict');
const {createHash}=require('node:crypto');
const [game,original]=process.argv.slice(2);
const source=fs.readFileSync(path.join(__dirname,'../src/Module.c'),'utf8');
const builds=source;
const hashes=Array.from(builds.matchAll(/\{\{((?:0x[\dA-F]{2},?){32})\}/gi),m=>Buffer.from(m[1].split(',').map(Number)).toString('hex'));
const profiles=Array.from(source.matchAll(/\{(0x\w+),(0x\w+),(0x\w+)\}/g),m=>m.slice(1).map(Number));
assert.equal(profiles.length,2);
function image(file,expected){
    const b=fs.readFileSync(file);
    assert.equal(createHash('sha256').update(b).digest('hex'),expected,file);
    const u=i=>b.readUInt32LE(i),pe=u(60),base=u(pe+52);
    assert.equal(b.readUInt16LE(pe+4),0x14c);
    function offset(rva){
        for(let i=0,s=pe+24+b.readUInt16LE(pe+20);i<b.readUInt16LE(pe+6);i++,s+=40){
            const d=rva-u(s+12);
            if(d>=0 && d<u(s+16))return u(s+20)+d;
        }
        throw Error('RVA outside file '+rva.toString(16));
    }
    const check=(i,code)=>assert.equal(b.toString('hex',i,i+code.length/2),code);
    return {b,base,offset,u,check};
}
for(const [i,name] of ['CivilizationV.exe','CivilizationV_DX11.exe'].entries()){
    const {b,base,offset,u,check}=image(path.join(game,name),hashes[i]);
    if(!i){
        const header=fs.readFileSync(path.join(__dirname,'../src/Background.h'),'utf8');
        const va=Object.fromEntries(Array.from(header.matchAll(/(\w+)=(0x[\da-f]+)/gi),m=>[m[1],Number(m[2])]));
        const at=n=>offset(n-base);
        assert.equal(u(at(va.FrameSlot)),va.FrameMethod);
        assert.equal(u(at(va.GameView+12)),va.UpdateView);
        check(at(va.FrameMethod),'5156578bf1');
        check(at(0x4d0a58),'83f8027518');
        check(at(0x849fc0),'a1');
        assert.equal(u(at(0x849fc1)),va.Device);
        assert.equal(u(at(0x4d0b0a)),va.LastFrame);
        for(const [a,fn] of [[0x4d0b3b,'Prepare'],[0x4d0b93,'DrainFirst'],[0x4d0be0,'DrainCore'],
            [0x4d0c14,'DrainView'],[0x4d0c1e,'DrainEvents']]){
            check(at(a),'e8');
            assert.equal(a+5+b.readInt32LE(at(a)+1),va[fn]);
        }
        check(at(0x50096f),'c20400');
        console.log('PASS DX9 frame slot, device-lost branch, clock, event pumps and GameView update');
    }
    const [slot,method,queues]=profiles[i];
    assert.equal(u(offset(slot)),base+method);
    const thunk=offset(method);
    check(thunk,'83e904e9');
    const update=offset(method+8+b.readInt32LE(thunk+4));
    check(update,'e8');
    check(update+5,'f30f10442404f30f1100c20400');
    const reserve=update+5+b.readInt32LE(update+1);
    check(reserve,'a1');
    assert.equal(u(reserve+1),base+queues);
    check(reserve+5,'69c0800180005605');
    assert.equal(u(reserve+13),base+queues+0xc80);
    check(reserve+17,'8bb00001800083e60169f68000400003f06880000000');
    check(reserve+60,'c70080000000c74004ab000000');
    console.log('PASS',name,'vtable, calling convention, queue, record size and type');
}
const {offset,check}=image(original || path.join(game,'Assets/DLC/Expansion2/CvGameCore_Expansion2.dll'),
    'ee97e23b0b9502451881511a13fd3ff6fd8800bcc6cb0bab9ae4c08a6c0403a3');
const call=Number(source.match(/core\+(0x[0-9a-f]+)/i)[1])-12;
check(offset(call),'8b138b82700100008bcbffd0');
console.log('PASS original BNW timer call');
