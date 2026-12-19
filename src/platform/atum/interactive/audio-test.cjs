const assert=require('node:assert/strict');
const {BrowserPcmTransport,BrowserMicCapture}=require('./host.js');
async function run(){
    const nodes=[];
    const ac={state:'running',currentTime:0,sampleRate:48000,destination:{},
        createBuffer(c,n,r){
            const data=Array.from({length:c},()=>new Float32Array(n));
            return {length:n,duration:n/r,numberOfChannels:c,sampleRate:r,getChannelData:i=>data[i]};
        },
        createBufferSource(){
            const s={starts:[],stops:[],connect(){},disconnect(){this.disconnected=true;},
                start(t){this.starts.push(t);},stop(t){this.stops.push(t);}};nodes.push(s);return s;
        },
        createMediaStreamSource(){return {connect(){},disconnect(){}};},
        createScriptProcessor(){return {connect(){},disconnect(){}};},
        createGain(){return {gain:{value:1},connect(){},disconnect(){}};}
    };
    let written=0;
    const pcm=new BrowserPcmTransport(()=>ac,()=>({}),(_data,n)=>written+=n);
    assert.ok(pcm.streamStart(true));const samples=new Int16Array(2048).fill(1000);
    for(let i=0;i<20&&pcm.room();i++)assert.ok(pcm.write(samples));
    assert.equal(pcm.room(),0);assert.ok(nodes.length<=6&&nodes.length>=3);
    for(let i=1;i<nodes.length;i++)assert.ok(Math.abs(nodes[i].starts[0]-nodes[i-1].starts[0]-1024/44100)<1e-8);
    assert.ok(pcm.next<=ac.currentTime+.12);
    ac.currentTime=.1;for(const n of nodes.slice())n.onended();
    assert.ok(pcm.room());assert.ok(pcm.write(samples));
    ac.state='suspended';assert.equal(pcm.room(),0);assert.equal(pcm.write(samples),false);ac.state='running';
    const old=[...pcm.sources];assert.ok(pcm.streamStart(false));assert.equal(pcm.room(),0);
    assert.ok(old.every(n=>n.stops.length&&n.disconnected));assert.ok(written>0);
    // Exact loop boundary, replacement at same boundary and stop.
    const clip=new Int16Array(16000);
    assert.ok(pcm.loop(clip,16000,1,1));const current=pcm.current;
    ac.currentTime=.4;assert.ok(pcm.loop(clip,16000,1,2));const pending=pcm.pending;
    assert.ok(Math.abs(pending.start-current.start-1)<1e-8);
    assert.ok(pcm.loop(clip,16000,1,2));assert.equal(pcm.pending.start,pending.start);
    assert.ok(pending.source.disconnected);
    assert.ok(pcm.loop(null,0,0,0));assert.equal(pcm.sources.size,0);
    // Late permission grants never survive Stop.
    let resolve,stops=0,status='';
    const track={stop(){++stops;}},stream={getTracks:()=>[track]};
    const media={getUserMedia:()=>new Promise(r=>resolve=r)};
    const mic=new BrowserMicCapture(()=>ac,()=>media,s=>status=s);
    assert.ok(mic.start());mic.stop();resolve(stream);await Promise.resolve();assert.equal(stops,1);assert.equal(mic.stream,null);
    assert.ok(mic.start());resolve(stream);await Promise.resolve();assert.ok(mic.processor&&mic.active);
    assert.equal(mic.silence.gain.value,0);
    mic.feed(new Float32Array(480).fill(.25),48000);
    const captured=mic.read(512);assert.equal(captured.length,160);assert.ok(captured.every(x=>x===8192));
    mic.feed(new Float32Array(441).fill(-.25),44100);
    assert.equal(mic.read(512).length,160);
    for(let i=0;i<100;i++)mic.feed(new Float32Array(480).fill(.5),48000);
    assert.equal(mic.count,8192);mic.stop();assert.equal(stops,2);assert.equal(mic.count,0);
    const denied=new BrowserMicCapture(()=>ac,()=>({getUserMedia:()=>Promise.reject(Error('denied'))}),s=>status=s);
    assert.ok(denied.start());await Promise.resolve();assert.equal(denied.active,false);assert.match(status,/denied/);
    console.log('WASM audio transport PASS | bounded contiguous stereo queue | loop boundary replacement | stop fence | mic 48k/44.1k -> 16k | permission races');
}
run().catch(e=>{console.error(e);process.exitCode=1;});
