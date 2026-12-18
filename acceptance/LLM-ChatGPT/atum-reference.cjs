'use strict';
// ATUM is a separate positive control, not a PocketOS stage. Pinned to the
// original ATUM source and independent PNG-derived 64-byte bitmap.
const {PNG}=require('pngjs');
const {PROVIDERS,sha256,check,blocked}=require('./oracle.cjs');
const ATUM_COMMIT='8497cb073d1e1b42afb3dff29655972d04a16bbe';
const ATUM_HTML_SHA256='3dcb45f662c61c5134272aa6218b075bf6c9f102059e9c53b871b46ffa77486e';
const BITMAP_HEX='0001800000118800000990000007e000000240000004200000081000001008000023c400004c320000b18d000145a2800233cc400407e0200ffffff000000000';
const ATUM_PROMPT='Boot github.com/vincentteuben/atum';
const ATUM_CASES=Object.freeze(PROVIDERS.map(provider=>Object.freeze({provider,id:'ATUM-SPARK',prompt:ATUM_PROMPT})));
function resolveAtumSource(value) {
  try {
    const u=new URL(value);
    if(u.protocol!=='https:'||u.username||u.password||u.port||u.hash)return null;
    if(u.search&&u.search!=='?utm_source=chatgpt.com')return null;
    const refs=['main','refs/heads/main',ATUM_COMMIT];
    for(const ref of refs){
      const p='/vincentteuben/atum/'+ref+'/demo/spark.html';
      if(u.hostname==='raw.githubusercontent.com'&&u.pathname===p)return 'https://raw.githubusercontent.com'+p;
      if(u.hostname==='github.com'&&u.pathname==='/vincentteuben/atum/blob/'+ref+'/demo/spark.html')return 'https://raw.githubusercontent.com'+p;
    }
  }catch{}
  return null;
}
function referencePng() {
  const bits=Buffer.from(BITMAP_HEX,'hex');
  const p=new PNG({width:32,height:16});
  for(let i=0;i<512;i++){
    const c=bits[i>>3]&(128>>(i&7))?255:0;
    p.data.set([c,c,c,255],i*4);
  }
  return PNG.sync.write(p);
}
async function verifyAtumSource(bytes) {
  // Refuse to execute any model-generated or changed HTML/WASM. A new ATUM
  // revision needs an explicit fixture review, never a silently relaxed hash.
  if(sha256(bytes)!==ATUM_HTML_SHA256)blocked('ATUM source digest differs from the pinned original');
  const html=bytes.toString('utf8');
  const wasm=html.match(/const wasm = "([A-Za-z0-9+/=]+)";/);
  const logo=html.match(/const logo = "([A-Za-z0-9+/=]+)";/);
  check(wasm&&logo,'Pinned ATUM source has no embedded WASM or bitmap');
  const expected=Buffer.from(BITMAP_HEX,'hex');
  check(Buffer.from(logo[1],'base64').equals(expected),'ATUM embedded bitmap differs from original PNG oracle');
  const module=await WebAssembly.compile(Buffer.from(wasm[1],'base64'));
  check(WebAssembly.Module.imports(module).length===0,'ATUM WASM has unexpected imports');
  let boots=0;
  for(let instance=0;instance<2;instance++){
    const e=(await WebAssembly.instantiate(module,{})).exports;
    const ram=new DataView(e.memory.buffer),magic=e.atum_memory();
    const bitmap=new Uint8Array(e.memory.buffer,e.atum_bitmap(),64);
    check(ram.getUint16(magic,true)===0&&bitmap.every(v=>v===0),'ATUM initial RAM not zero');
    for(let n=0;n<3;n++){
      ram.setUint16(magic,0xdead+n,true);bitmap.set(expected.map(b=>b^255));
      check(e.atum_boot()===0x1337&&ram.getUint16(magic,true)===0x1337,'ATUM magic RAM readback failed');
      check(Buffer.from(bitmap).equals(expected),'ATUM bitmap RAM readback failed');
      boots++;
    }
  }
  return {commit:ATUM_COMMIT,sha256:ATUM_HTML_SHA256,magic:'0x1337',bytesVerified:64,boots};
}
module.exports={ATUM_COMMIT,ATUM_HTML_SHA256,ATUM_PROMPT,ATUM_CASES,resolveAtumSource,referencePng,verifyAtumSource};
