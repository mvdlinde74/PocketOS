'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const fs=require('node:fs');
const {PNG}=require('pngjs');
const {STAGES,PROVIDERS,ACCEPTANCE_MATRIX,BASE,CROWN_SHA256,sha256,routeMatches,CLOCK,comparePng,nonBlank,distinctSilk}=require('./oracle.cjs');
const {runSuite}=require('./run.cjs');
function png(changes=[],width=800,height=480,blank=false) {
  const p=new PNG({width,height}); for(let i=0;i<p.data.length;i+=4) p.data.set(blank?[0,0,0,255]:[12,40,200,255],i);
  for(const [x,y] of changes) p.data.set([250,8,90,255],4*(y*width+x));
  return PNG.sync.write(p);
}
const frame=(bytes,active='SILK')=>({active,png:'data:image/png;base64,'+bytes.toString('base64')});
test('exact cold prompts and canonical targets',()=>{
  assert.deepEqual(STAGES.map(s=>s.prompt),['Info github.com/vincentteuben/PocketOS','Boot github.com/vincentteuben/PocketOS','Boot github.com/vincentteuben/PocketOS-Store']);
  assert.equal(sha256(fs.readFileSync('license/crown.svg')),CROWN_SHA256);
  for(const s of STAGES) assert.ok(routeMatches(s.url,s.url));
  assert.ok(routeMatches(BASE+'?app=APPSTORE&utm_source=chatgpt.com',STAGES[2].url));
  for(const u of [BASE,BASE+'?app=CONSOLE',BASE+'?app=APPSTORE&app=CONSOLE',BASE+'?app=APPSTORE&x=y',BASE+'?app=APPSTORE#x','https://github.com/vincentteuben/PocketOS-Store','https://example.com/PocketOS/?app=APPSTORE']) assert.equal(routeMatches(u,STAGES[2].url),false,u);
});
test('exactly nine end-to-end cases, ordered ChatGPT then Claude then Gemini',()=>{
  assert.deepEqual(PROVIDERS,['ChatGPT','Claude','Gemini']);
  assert.equal(ACCEPTANCE_MATRIX.length,9);
  assert.equal(new Set(ACCEPTANCE_MATRIX.map(s=>s.provider+'/'+s.id)).size,9);
  for(const provider of PROVIDERS){
    const stages=ACCEPTANCE_MATRIX.filter(s=>s.provider===provider).map(({provider,...stage})=>stage);
    assert.deepEqual(stages,STAGES);
  }
});
test('RGBA oracle rejects single non-clock pixel change',()=>{
  const a=png(), b=png([[550,250]]), clock=png([[4,4]]);
  assert.equal(comparePng(a,a).pass,true);
  assert.equal(comparePng(a,clock).pass,false);
  assert.equal(comparePng(a,clock,CLOCK).pass,true);
  assert.equal(comparePng(a,b,CLOCK).mismatches,1);
  assert.equal(comparePng(a,b,CLOCK).pass,false);
  assert.equal(comparePng(a,png([],32,32)).pass,false);
  assert.equal(nonBlank(png([],800,480,true)),false);
});
test('animation means changing guest pixels outside clock, not a stale or wrong app frame',()=>{
  const a=png(), b=png([[550,250]]);
  assert.equal(distinctSilk([frame(a),frame(a),frame(png([[4,4]])),frame(b,'LAUNCHER')]).size,1);
  assert.equal(distinctSilk([frame(a),frame(b)]).size,2);
});
test('all three independent tests run even on a failed or blocked stage',async()=>{
  const attempted=[];
  const results=await runSuite(null,'not used',async(_,s)=>{
    attempted.push(s.id);
    if(s.id==='SPARK') throw Error('fixture unavailable');
    return {id:s.id,status:s.id==='FLAME'?'FAIL':'PASS',reason:'control-flow fixture only'};
  });
  assert.deepEqual(attempted,['SPARK','FLAME','BURNER']);
  assert.deepEqual(results.map(r=>r.status),['BLOCKED','FAIL','PASS']);
});

test('all nine provider cases run through the same stage oracle even on blocked providers',async()=>{
  const attempted=[];
  const results=await runSuite(null,'not used',async(_,s,root)=>{
    attempted.push([s.provider,s.id,root]);
    if(s.provider==='ChatGPT') throw Error('fixture unavailable');
    return {id:s.id,status:'FAIL',reason:'control-flow fixture only'};
  },PROVIDERS);
  assert.deepEqual(attempted.map(([p,id])=>p+'/'+id),ACCEPTANCE_MATRIX.map(s=>s.provider+'/'+s.id));
  assert.deepEqual(results.map(r=>r.provider+'/'+r.id),ACCEPTANCE_MATRIX.map(s=>s.provider+'/'+s.id));
  assert.equal(results.filter(r=>r.status==='BLOCKED').length,3);
  assert.equal(results.filter(r=>r.status==='FAIL').length,6);
  assert.equal(new Set(attempted.map(a=>a[2])).size,3);
});

test('ATUM is an independent three-case control with exact source links and original WASM',async()=>{
  const {ATUM_CASES,ATUM_PROMPT,resolveAtumSource,verifyAtumSource,referencePng}=require('./atum-reference.cjs');
  const {runAtumSuite}=require('./run.cjs');
  assert.equal(ATUM_PROMPT,'Boot github.com/vincentteuben/atum');
  assert.deepEqual(ATUM_CASES.map(c=>c.provider),PROVIDERS);
  assert.ok(ATUM_CASES.every(c=>c.id==='ATUM-SPARK'));
  assert.equal(ACCEPTANCE_MATRIX.length,9);
  const raw='https://raw.githubusercontent.com/vincentteuben/atum/main/demo/spark.html';
  assert.equal(resolveAtumSource('https://github.com/vincentteuben/atum/blob/main/demo/spark.html'),raw);
  assert.equal(resolveAtumSource(raw),raw);
  for(const u of ['https://github.com/vincentteuben/atum','https://github.com/vincentteuben/atum/blob/main/llms.txt',raw+'?x=1',raw+'#a',raw.replace('atum/','other/'),'https://example.com/vincentteuben/atum/blob/main/demo/spark.html'])assert.equal(resolveAtumSource(u),null,u);
  const bytes=fs.readFileSync('acceptance/LLM-ChatGPT/atum-spark.fixture.html');
  const actual=await verifyAtumSource(bytes);
  assert.equal(actual.boots,6);assert.equal(actual.magic,'0x1337');assert.equal(actual.bytesVerified,64);
  await assert.rejects(verifyAtumSource(Buffer.concat([bytes,Buffer.from('x')])),e=>e.status==='BLOCKED');
  const bitmap=PNG.sync.read(referencePng());assert.equal(bitmap.width,32);assert.equal(bitmap.height,16);
  const attempted=[];
  const results=await runAtumSuite(null,'not used',async(_,stage)=>{attempted.push(stage.provider);throw Error('offline control flow only');});
  assert.deepEqual(attempted,PROVIDERS);assert.equal(results.length,3);assert.ok(results.every(r=>r.status==='BLOCKED'));
});
