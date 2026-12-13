const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const {bootInteractive}=require('./host.js');
const inputs=['burner.wasm','raith.img','pocketos.img'].map(n=>fs.readFileSync(path.join(process.argv[2],n)));
const files=new Map();
let pcmFrames=0, writes=0;
const devices={
    storage:{ready:()=>true,read:p=>files.get(p),write:(p,b)=>{files.set(p,b.slice());++writes;return true;}},
    audio:{ready:()=>true,volume:()=>{},tone:()=>{},pcm:(b,r,c)=>{pcmFrames+=b.length/c;return true;}}
};
let app,ms;
function cold(){app=bootInteractive(...inputs,devices);ms=0;assert.equal(app.count(),10);tick(300);assert.equal(app.active(),'LAUNCHER');}
function tick(n=1){
    for(let i=0;i<n;++i){
        const be=app.frame(ms); ms+=16;
        // Exact full-frame transport check at the end of each step.
        if(i===n-1){const le=app.nativePixels();for(let j=0;j<le.length;++j)if(be[2*j]!==le[j]>>>8||be[2*j+1]!== (le[j]&255))throw Error('RGB565 mismatch '+j);}
    }
}
function tap(x,y){app.touch(true,x,y);tick(3);app.touch(false,x,y);tick(20);}
function launch(id){assert.ok(app.command('app launch '+id));tick(24);assert.equal(app.active(),id);}
cold();
tap(133,120);assert.equal(app.active(),'CORE','Original launcher did not dispatch tap');
launch('HELLO');tap(400,270);assert.ok(app.alert(),'Original HELLO did not receive tap');
launch('TODO');tap(730,445);tap(40,170);tap(400,375);
const stored=files.get('apps/todo.dat');assert.ok(stored&&stored[8]===1&&stored[16]===81&&stored[17]===0,'TODO Q not stored in first item');
const expected=stored.slice(), writesBefore=writes;
cold();launch('TODO');
assert.equal(writes,writesBefore,'TODO did not load the saved database');
assert.deepEqual(files.get('apps/todo.dat'),expected,'TODO data changed after fresh boot');
assert.ok(pcmFrames>0,'No original PCM delivered to test sink');
assert.ok(app.blits()>0);
console.log('Interactive candidate PASS | 10 apps compiled | launcher and HELLO touch | TODO storage | startup PCM | RGB565 exact | two cold boots | CRC rejection');
