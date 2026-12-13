// The browser supplies transport and device services, never guest graphics.
function bootInteractive(burner, raithImage, pocketImage, devices) {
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
    const storageLimit = 65536;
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
        imu_read(ptr){const a=devices.motion?.sample();if(!Array.isArray(a)||a.length!==6||!a.every(Number.isFinite))return 0;new Float32Array(pocket.memory.buffer,ptr>>>0,6).set(a);return 1;},
        clock_micros: () => Math.floor(performance.now()*1000)>>>0,
        clock_seconds: () => { const n=devices.clock.seconds(); return Number.isInteger(n)&&n>=0&&n<86400?n:-1; },
        storage_ready: () => devices.storage.ready() ? 1 : 0,
        read(ptr, dest, cap) {
            try {
                const path = string(ptr);
                if (!allowedPath(path) || !devices.storage.ready()) return -1;
                const value = devices.storage.read(path);
                if (!value || value.length > (cap >>> 0) || value.length > storageLimit) return -1;
                bytes(dest, value.length).set(value); return value.length;
            } catch (_) { return -1; }
        },
        write(ptr, src, n) {
            try {
                const path = string(ptr);
                if (!allowedPath(path) || (n >>> 0) > storageLimit || !devices.storage.ready()) return 0;
                return devices.storage.write(path, bytes(src,n).slice()) ? 1 : 0;
            } catch (_) { return 0; }
        },
        audio_ready: () => devices.audio.ready() ? 1 : 0,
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
                        if(!pocket||count!==384000||pocket.pocket_frame(Math.round(seconds*1000)))return 1;
                        new Uint16Array(raith.memory.buffer,output,count).set(new Uint16Array(pocket.memory.buffer,pocket.pocket_pixels(),count));
                        return 0;
                    }}}).exports;
                    result=raith.kernel();
                    if(result!==0||raith.raith_width()!==800||raith.raith_height()!==480)return 0;
                } else if (which === 'pocket') {
                    const required=WebAssembly.Module.imports(module);
                    if(required.some(i=>i.module!=='pocket_host'||i.kind!=='function'||!Object.hasOwn(device,i.name)))throw Error('PocketOS ABI');
                    pocket=new WebAssembly.Instance(module,{pocket_host:device}).exports;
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
            return new Uint8Array(raith.memory.buffer,raith.raith_pixels(),768000);
        },
        nativePixels:()=>new Uint16Array(pocket.memory.buffer,pocket.pocket_pixels(),384000),
        active:()=>string(pocket.pocket_active()),
        count:()=>pocket.pocket_count(),
        alert:()=>!!pocket.pocket_alert(),
        reset:()=>!!pocket.pocket_reset(),
        touch:(down,x,y)=>pocket.pocket_touch(down?1:0,x,y),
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
if(typeof module!=='undefined')module.exports={bootInteractive};
