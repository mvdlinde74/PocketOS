// The browser supplies transport and device services, never guest graphics.
function bootInteractive(burner, raithImage, pocketImage, devices, width=800, height=480) {
    if(!((width===800&&height===480)||(width===1600&&height===960)))
        throw Error('Unsupported PocketOS framebuffer dimensions');
    const pixelCount=width*height;
    const memory = new Uint8Array(1024 * 1024);
    const pocketAddress = 4096;
    if (raithImage.length > pocketAddress || pocketImage.length > memory.length - pocketAddress)
        throw Error('BOOT image exceeds storage');
    memory.set(raithImage, 0); memory.set(pocketImage, pocketAddress);
    let loader, raith, pocket, which = '', calls = 0, lastError;
    const bytes = (ptr, n) => new Uint8Array(pocket.memory.buffer, ptr >>> 0, n >>> 0);
    function string(ptr) {
        const view = new Uint8Array(pocket.memory.buffer);
        const start = ptr >>> 0;
        if (start >= view.length) throw Error('Invalid guest string');
        let end = start;
        while (end < view.length && end - start < 96 && view[end]) ++end;
        if (end === view.length || end - start === 96) throw Error('Unterminated guest string');
        return new TextDecoder().decode(view.subarray(start, end));
    }
    const allowedPath = p => /^apps\/[a-zA-Z0-9_.-]{1,48}$/.test(p) && !p.endsWith('/..');
    // Retain the general 64 KiB limit; only the two actual RIDDIM assets
    // have larger, explicit per-file limits from their bounded codecs.
    const storageLimit = p=>p==='apps/riddim-v2.project'?110000:p==='apps/riddim-sample.wav'?66048:65536;
    const requests=new Map();
    const allowedHTTP=new Set(['/pocketos-api/hello.pos','/pocketos-api/scene/off','/pocketos-api/scene/full','/pocketos-api/scene/cozy','/pocketos-api/scene/pauper']);
    const device = {
        http_get(urlPtr,out,cap){
            try{
                const url=string(urlPtr);
                if(!allowedHTTP.has(url)||cap<2||cap>770)return -1;
                const view=bytes(out,cap);view[0]=0;
                let entry=requests.get(url);
                if(!entry){
                    if(!devices.network?.request||requests.size>=5)return -1;
                    entry={done:false};requests.set(url,entry);
                    Promise.resolve().then(()=>devices.network.request(url,cap-1)).then(result=>{entry.result=result;entry.done=true;},()=>{entry.done=true;});
                    return -2;
                }
                if(!entry.done)return -2;
                requests.delete(url);
                const result=entry.result;
                if(!result||!Number.isInteger(result.status)||result.status<100||result.status>599)return -1;
                const data=result.bytes;
                if(!(data instanceof Uint8Array)||data.length>=cap||data.includes(0))return -1;
                view.set(data);view[data.length]=0;return result.status;
            }catch(_){return -1;}
        },
        network_online:()=>devices.network?.online()===true?1:0,
        battery_read(){const b=devices.battery?.sample();return b&&Number.isInteger(b.percent)&&b.percent>=0&&b.percent<=100&&typeof b.charging==='boolean'?2*b.percent+Number(b.charging):-1;},
        atan2: (y,x)=>Math.atan2(y,x),
        math_pow:Math.pow,math_exp:Math.exp,math_log:Math.log,
        math_log10:Math.log10,math_tan:Math.tan,math_fmod:(x,y)=>x%y,
        imu_read(ptr){const a=devices.motion?.sample();if(!Array.isArray(a)||a.length!==6||!a.every(Number.isFinite))return 0;new Float32Array(pocket.memory.buffer,ptr>>>0,6).set(a);return 1;},
        clock_micros: () => Math.floor(performance.now()*1000)>>>0,
        clock_seconds: () => { const n=devices.clock.seconds(); return Number.isInteger(n)&&n>=0&&n<86400?n:-1; },
        clock_date: () => { const n=devices.clock.date?.();return Number.isInteger(n)&&n>=19700101&&n<=99991231?n:-1; },
        storage_ready: () => devices.storage.ready() ? 1 : 0,
        read(ptr, dest, cap) {
            try {
                const path = string(ptr);
                if (!allowedPath(path) || !devices.storage.ready()) return -1;
                const value = devices.storage.read(path);
                if (value==null)return -2;
                if (!(value instanceof Uint8Array))return -1;
                if (value.length > (cap >>> 0) || value.length > storageLimit(path))return -3;
                bytes(dest, value.length).set(value); return value.length;
            } catch (_) { return -1; }
        },
        write(ptr, src, n) {
            try {
                const path = string(ptr);
                if (!allowedPath(path) || (n >>> 0) > storageLimit(path) || !devices.storage.ready()) return 0;
                return devices.storage.write(path, bytes(src,n).slice()) ? 1 : 0;
            } catch (_) { return 0; }
        },
        audio_ready: () => devices.audio.ready() ? 1 : 0,
        stream_start:start=>devices.audio.streamStart?.(!!start)?1:0,
        stream_room:()=>devices.audio.streamRoom?.()===1024?1024:0,
        stream_write(ptr,count){
            if(count!==1024)return 0;
            try{return devices.audio.streamWrite?.(new Int16Array(pocket.memory.buffer,ptr>>>0,count*2).slice())?1:0;}
            catch(_){return 0;}
        },
        loop_pcm(ptr,count,rate,channels,mode){
            if(mode===0)return devices.audio.loop?.(null,0,0,0)?1:0;
            if((mode!==1&&mode!==2)||!Number.isInteger(count)||count<=0||count>1048576||rate<8000||rate>192000||(channels!==1&&channels!==2))return 0;
            try{return devices.audio.loop?.(new Int16Array(pocket.memory.buffer,ptr>>>0,count*channels).slice(),rate,channels,mode)?1:0;}
            catch(_){return 0;}
        },
        capture_start:start=>devices.audio.captureStart?.(!!start)?1:0,
        capture_read(ptr,capacity){
            if(!Number.isInteger(capacity)||capacity<=0||capacity>512)return -1;
            try{
                const samples=devices.audio.captureRead?.(capacity);
                if(!(samples instanceof Int16Array)||samples.length>capacity)return 0;
                new Int16Array(pocket.memory.buffer,ptr>>>0,samples.length).set(samples);return samples.length;
            }catch(_){return -1;}
        },
        volume: v => devices.audio.volume(Math.max(0, Math.min(100,v))),
        tone: (hz, ms) => { if(hz>0 && hz<=20000 && ms>0 && ms<=10000) devices.audio.tone(hz,ms); },
        pcm(ptr, count, rate, channels) {
            if ((channels!==1 && channels!==2) || rate<8000 || rate>192000 || count<=0 || count>rate*30) return 0;
            return devices.audio.pcm(new Int16Array(pocket.memory.buffer,ptr>>>0,count*channels).slice(),rate,channels) ? 1 : 0;
        }
    };
    const imports = {atum: {
        capacity: () => memory.length,
        read: a => (a >>> 0) < memory.length ? memory[a] : -1,
        write: () => 0,
        execute(ptr, size, resultPtr) {
            try {
                ++calls;
                const module = new WebAssembly.Module(new Uint8Array(loader.memory.buffer,ptr,size).slice());
                let result;
                if (which === 'raith') {
                    const required=WebAssembly.Module.imports(module);
                    if(required.length!==1||required[0].module!=='raith'||required[0].name!=='render'||required[0].kind!=='function') throw Error('RAITH ABI');
                    raith=new WebAssembly.Instance(module,{raith:{render(seconds,output,count){
                        if(!pocket||count!==pixelCount||pocket.pocket_frame(Math.round(seconds*1000)))return 1;
                        new Uint16Array(raith.memory.buffer,output,count).set(new Uint16Array(pocket.memory.buffer,pocket.pocket_pixels(),count));
                        return 0;
                    }}}).exports;
                    result=raith.kernel();
                    if(result!==0||raith.raith_width()!==width||raith.raith_height()!==height)return 0;
                } else if (which === 'pocket') {
                    const required=WebAssembly.Module.imports(module);
                    if(required.some(i=>i.module!=='pocket_host'||i.kind!=='function'||!Object.hasOwn(device,i.name)))throw Error('PocketOS ABI');
                    pocket=new WebAssembly.Instance(module,{pocket_host:device}).exports;
                    if(pocket.pocket_width()!==width||pocket.pocket_height()!==height)
                        throw Error('PocketOS framebuffer dimensions do not match RAITH');
                    pocket.__wasm_call_ctors(); result=pocket.kernel();
                    if(result!==0x1337)return 0;
                } else return 0;
                new DataView(loader.memory.buffer).setInt32(resultPtr,result,true); return 1;
            } catch (e) {lastError=e;return 0;}
        }
    }};
    loader=new WebAssembly.Instance(new WebAssembly.Module(burner),imports).exports;
    // Same rejection oracle as the accepted FOUNTAIN host.
    for(const address of [0,pocketAddress]){
        memory[address+20]^=1;
        if(loader.burner_boot(address)||calls)throw Error('ATUM CRC rejection failed');
        memory[address+20]^=1;
    }
    which='raith';
    if(!loader.burner_boot(0)||loader.burner_result()!==0)throw Error('ATUM -> RAITH: '+(lastError||'boot failed'));
    which='pocket';
    if(!loader.burner_boot(pocketAddress)||loader.burner_result()!==0x1337||calls!==2)throw Error('ATUM -> PocketOS: '+(lastError||'boot failed'));
    return {
        frame(ms) {
            if(raith.raith_frame(ms/1000))throw Error('RAITH frame failed');
            return new Uint8Array(raith.memory.buffer,raith.raith_pixels(),pixelCount*2);
        },
        nativePixels:()=>new Uint16Array(pocket.memory.buffer,pocket.pocket_pixels(),pixelCount),
        active:()=>string(pocket.pocket_active()),
        count:()=>pocket.pocket_count(),
        alert:()=>!!pocket.pocket_alert(),
        transitionActive:()=>!!pocket.pocket_transition_active(),
        reset:()=>!!pocket.pocket_reset(),
        suspendAudio:()=>pocket.pocket_suspend_audio?.(),
        touch:(down,x,y)=>pocket.pocket_touch(down?1:0,x,y),
        keyboardPresent:present=>pocket.pocket_keyboard_present(present?1:0),
        textFocus:()=>!!pocket.pocket_text_focus(),
        textKey:code=>!!pocket.pocket_text_key(code),
        keys:mask=>pocket.pocket_keys(mask),
        action:id=>pocket.pocket_action(id),
        inputProbe:field=>pocket.pocket_input_probe(field),
        command(text){
            const data=new TextEncoder().encode(text);
            if(data.length>=96||data.includes(0))return false;
            bytes(pocket.pocket_command_buffer(),data.length).set(data);
            return pocket.pocket_command(data.length)===1;
        },
        networkStatus:()=>pocket.pocket_network_status(),
        powerPercent:()=>pocket.pocket_power_percent(),
        powerCharging:()=>pocket.pocket_power_charging(),
        imuReady:()=>pocket.pocket_imu_ready()===1,
        imuRoll:()=>pocket.pocket_imu_roll(),
        heapTest:()=>pocket.pocket_heap_test()===1,
        perfComplete:()=>pocket.pocket_perf_complete()===1,
        clockText:()=>string(pocket.pocket_clock_text()),
        ipcPayload:()=>string(pocket.pocket_ipc_payload()),
        blits:()=>pocket.pocket_blits()
    };
}


// Browser queue, not a second sequencer: the guest is clocked by requested
// PCM frames. Web Audio owns only bounded, copied PCM nodes. Every method
// runs on the page thread; no guest code runs in an audio callback.
class BrowserPcmTransport {
    constructor(context,output,onFrames=()=>{},onError=()=>{}){
        this.context=context;this.output=output;this.onFrames=onFrames;this.onError=onError;
        this.sources=new Set();this.mode='idle';this.next=0;this.current=null;this.pending=null;
    }
    ready(){return this.context()?.state==='running';}
    buffer(data,rate,channels){
        const ac=this.context(),b=ac.createBuffer(channels,data.length/channels,rate);
        for(let c=0;c<channels;++c){const out=b.getChannelData(c);for(let i=0;i<out.length;++i)out[i]=data[i*channels+c]/32768;}
        return b;
    }
    node(buffer,when,loop=false){
        const s=this.context().createBufferSource();s.buffer=buffer;s.loop=loop;s.connect(this.output());
        this.sources.add(s);s.onended=()=>{this.sources.delete(s);try{s.disconnect();}catch(_){}};
        try{s.start(when);}catch(e){this.sources.delete(s);try{s.disconnect();}catch(_){}throw e;}
        return s;
    }
    cut(s){if(!s)return;try{s.stop();}catch(_){}try{s.disconnect();}catch(_){}this.sources.delete(s);}
    stop(){
        for(const s of this.sources)this.cut(s);
        this.sources.clear();this.mode='idle';this.next=0;this.current=this.pending=null;
    }
    streamStart(start){
        if(!start){if(this.mode==='stream')this.stop();return true;}
        if(!this.ready())return false;
        this.stop();this.mode='stream';return true;
    }
    room(){
        if(this.mode!=='stream'||!this.ready()||this.sources.size>=6)return 0;
        const now=this.context().currentTime,start=this.next>now?this.next:now+0.02;
        return start+1024/44100<=now+0.12?1024:0;
    }
    write(data){
        if(!(data instanceof Int16Array)||data.length!==2048||!this.room())return false;
        try{
            const ac=this.context(),when=this.next>ac.currentTime?this.next:ac.currentTime+0.02;
            this.node(this.buffer(data,44100,2),when);
            this.next=when+1024/44100;this.onFrames(data,1024);return true;
        }catch(e){this.onError(e);return false;}
    }
    loop(data,rate,channels,mode){
        if(mode===0){if(this.mode==='loop')this.stop();return true;}
        if(!this.ready()||!(data instanceof Int16Array)||!data.length)return false;
        try{
            const ac=this.context(),now=ac.currentTime,buffer=this.buffer(data,rate,channels);
            if(mode===1){
                this.stop();
                const start=now+0.02,source=this.node(buffer,start,true);
                this.current={buffer,start,source};this.mode='loop';this.onFrames(data,buffer.length);return true;
            }
            if(mode!==2||this.mode!=='loop'||!this.current||this.current.buffer.sampleRate!==rate||this.current.buffer.numberOfChannels!==channels)return false;
            if(this.pending&&now>=this.pending.start){this.current=this.pending;this.pending=null;}
            const old=this.current;
            // Keep at most current and next loop. Replacement is scheduled
            // at a real AudioContext cycle boundary, not the GUI frame.
            const boundary=this.pending?this.pending.start:old.start+Math.max(1,Math.ceil((now-old.start+0.005)/old.buffer.duration))*old.buffer.duration;
            const source=this.node(buffer,boundary,true);
            try{old.source.stop(boundary);}catch(e){this.cut(source);throw e;}
            if(this.pending)this.cut(this.pending.source);
            this.pending={buffer,start:boundary,source};this.onFrames(data,buffer.length);return true;
        }catch(e){this.onError(e);return false;}
    }
}

// Bounded capture FIFO. Only an explicit guest Record request opens a
// MediaStream. Stop invalidates pending permission requests, disconnects
// the processor and releases every track. Samples are never monitored.
class BrowserMicCapture {
    constructor(context,media,onStatus=()=>{}){
        this.context=context;this.media=media;this.onStatus=onStatus;
        this.fifo=new Int16Array(8192);this.head=0;this.count=0;this.generation=0;this.active=false;
        this.phase=0;this.sum=0;this.n=0;this.stream=this.source=this.processor=this.silence=null;
    }
    start(){
        const ac=this.context(),media=this.media();
        if(!ac||ac.state!=='running'||!media?.getUserMedia||!ac.createScriptProcessor){this.onStatus('Microphone unavailable: audio must be active on a secure origin.');return false;}
        this.stop();this.active=true;const generation=this.generation;
        this.onStatus('Microphone: requesting permission');
        // Asynchronous request is fenced by generation; a late grant after
        // Stop or navigation is released, never connected or retained.
        let request;
        try{request=media.getUserMedia({audio:{channelCount:1},video:false});}
        catch(e){this.stop();this.onStatus('Microphone: '+e.message);return false;}
        Promise.resolve(request).then(stream=>{
            if(generation!==this.generation||!this.active){for(const t of stream.getTracks())t.stop();return;}
            this.stream=stream;
            try{
                const rate=ac.sampleRate;
                if(!Number.isFinite(rate)||rate<16000)throw Error('Unsupported input rate');
                this.source=ac.createMediaStreamSource(stream);
                this.processor=ac.createScriptProcessor(1024,1,1);
                this.silence=ac.createGain();this.silence.gain.value=0;
                this.processor.onaudioprocess=e=>{
                    if(!this.active||generation!==this.generation)return;
                    this.feed(e.inputBuffer.getChannelData(0),rate);
                };
                this.source.connect(this.processor);this.processor.connect(this.silence);this.silence.connect(ac.destination);
                this.onStatus('Microphone: recording mono PCM');
            }catch(e){this.stop();this.onStatus('Microphone: '+e.message);}
        },e=>{if(generation===this.generation){this.stop();this.onStatus('Microphone: '+(e.message||'permission denied'));}});
        return true;
    }
    feed(samples,rate){
        // Box filter + rational rate accumulator, including 44.1 kHz.
        // FIFO overflow drops new data rather than allocating or overwriting.
        for(const x of samples){
            this.sum+=Number.isFinite(x)?x:0;++this.n;this.phase+=16000;
            if(this.phase>=rate){
                this.phase-=rate;
                if(this.count<this.fifo.length){
                    const value=Math.round(this.sum/this.n*32768);
                    this.fifo[(this.head+this.count)%this.fifo.length]=Math.max(-32768,Math.min(32767,value));++this.count;
                }
                this.sum=0;this.n=0;
            }
        }
    }
    read(capacity){
        const n=Math.min(capacity,this.count),out=new Int16Array(n);
        for(let i=0;i<n;++i)out[i]=this.fifo[(this.head+i)%this.fifo.length];
        this.head=(this.head+n)%this.fifo.length;this.count-=n;return out;
    }
    stop(){
        ++this.generation;this.active=false;
        if(this.processor)this.processor.onaudioprocess=null;
        for(const node of [this.source,this.processor,this.silence])if(node)try{node.disconnect();}catch(_){}
        if(this.stream)for(const track of this.stream.getTracks())track.stop();
        this.stream=this.source=this.processor=this.silence=null;
        this.head=this.count=this.phase=this.sum=this.n=0;
        this.onStatus('Microphone: stopped');
        return true;
    }
}
if(typeof module!=='undefined')module.exports={bootInteractive,BrowserPcmTransport,BrowserMicCapture};
