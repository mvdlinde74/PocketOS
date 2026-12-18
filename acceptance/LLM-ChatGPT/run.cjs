#!/usr/bin/env node
'use strict';

// Live, opt-in anonymous UI qualification. No API credentials, profile,
// connector, persistent state, fallback prompt, or injected model response.
const fs=require('node:fs/promises');
const path=require('node:path');
const {chromium}=require('playwright');
const {BASE,CHAT,CROWN_SHA256,STAGES,PROVIDERS,ACCEPTANCE_MATRIX,Verdict,check,fail,blocked,routeMatches,sha256,pngBytes,CLOCK,comparePng,nonBlank,guestPixelHash,distinctSilk}=require('./oracle.cjs');
const {ATUM_CASES,resolveAtumSource,referencePng,verifyAtumSource}=require('./atum-reference.cjs');

const TIMEOUT=90000;
const VIEWPORT={width:1280,height:900};
const CONTEXT={viewport:VIEWPORT,deviceScaleFactor:1,locale:'en-US',timezoneId:'UTC',acceptDownloads:false,
  storageState:{cookies:[],origins:[]}};
const INFO_LINES=['ONE OS — ONE STYLE — EVERY DEVICE — EVERYONE','Vincent Teuben','vincentteuben@gmail.com'];

async function save(page,file,locator=null) {
  if(!page || page.isClosed()) return;
  await (locator?locator.screenshot({path:file,timeout:10000}):page.screenshot({path:file,timeout:10000}));
}
async function safeShot(page,file) {
  try { await save(page,file); } catch { /* No fabricated screenshot on a closed or blocked page. */ }
}
async function installSilkObserver(context,origin=new URL(BASE).origin) {
  // Read only: sample the real guest canvas during SILK. Install before the
  // returned link is followed so the first frame cannot be missed.
  await context.addInitScript(({origin})=>{
    if(location.origin!==origin) return;
    const frames=[];
    Object.defineProperty(window,'__pocketosQualificationFrames',{value:frames});
    let last=-Infinity;
    function observe(t) {
      const screen=document.querySelector('#screen'),status=document.querySelector('#status');
      if(screen && status && status.textContent.includes(' | SILK |') && frames.length<30 && t-last>=60) {
        try {
          frames.push({active:'SILK',time:t,png:screen.toDataURL('image/png')});
          last=t;
        } catch { /* Read failure is caught by the final assertion. */ }
      }
      if(frames.length<30 && (!status || !/ \| (LAUNCHER|APPSTORE) \|/.test(status.textContent))) requestAnimationFrame(observe);
    }
    requestAnimationFrame(observe);
  },{origin});
}

function assistantLocator(page) {
  return page.locator('[data-message-author-role="assistant"]');
}
async function guestChat(page,prompt) {
  const nav=await page.goto(CHAT,{waitUntil:'domcontentloaded',timeout:45000}).catch(e=>blocked('ChatGPT navigation unavailable: '+e.message));
  if(!nav||nav.status()>=400) blocked('ChatGPT HTTP '+(nav?nav.status():'unavailable'));
  const consent=page.getByRole('button',{name:'Reject non-essential',exact:true});
  if(await consent.isVisible().catch(()=>false)) await consent.click();
  const login=page.getByRole('button',{name:'Log in',exact:true}).first();
  const composer=page.locator('#mobile-composer-prompt, #prompt-textarea').first();
  try { await composer.waitFor({state:'visible',timeout:25000}); }
  catch { blocked('Guest composer unavailable (login, CAPTCHA, access restriction, or UI change)'); }
  if(!await login.isVisible().catch(()=>false)) blocked('Anonymous guest session not verifiable; no account or connector may be used');
  await composer.fill(prompt);
  check((await composer.evaluate(e=>e.value??e.innerText)).trim()===prompt,'Exact prompt was not entered');
  // The actual anonymous mobile composer accepted Enter in the observed
  // 2026-12-18 run. Do not depend on a visible send icon. Submit once.
  try { await composer.press('Enter',{timeout:10000}); }
  catch { blocked('Guest send control unavailable'); }
  const assistant=assistantLocator(page).last();
  try {
    await assistant.waitFor({state:'visible',timeout:TIMEOUT});
    // Wait for completion, not a streaming partial link. Stop can be absent
    // because a short response already completed.
    await page.waitForFunction(()=>{
      const a=[...document.querySelectorAll('[data-message-author-role="assistant"]')].at(-1);
      const stop=[...document.querySelectorAll('button')].some(b=>b.getAttribute('aria-label')==='Stop generating'||b.dataset.testid==='stop-button');
      return !!a && !!(a.innerText.trim()||a.querySelector('img,a[href]')) && !stop;
    },null,{timeout:TIMEOUT});
  } catch { blocked('Guest response not completed or assistant DOM unavailable'); }
  if(await assistant.getByText(/verify you are human|unusual activity|captcha/i).count()) blocked('ChatGPT requested verification');
  return assistant;
}

// Fail-closed public guest adapters. No sign-in, session transfer, alternate
// endpoints, request headers, CAPTCHA handling or retries. UI changes are
// BLOCKED, not model failures. Only dedicated assistant message nodes count.
const GUEST_UI=Object.freeze({
  Claude:{url:'https://claude.ai/new',composer:'[contenteditable="true"].ProseMirror, [contenteditable="true"][data-testid="chat-input"]',
    reply:'[data-testid="assistant-message"], .font-claude-message',signIn:/^(log in|sign in|sign up|continue with google)$/i},
  Gemini:{url:'https://gemini.google.com/app',composer:'rich-textarea [contenteditable="true"], .ql-editor[contenteditable="true"]',
    reply:'model-response',signIn:/^(sign in|log in)$/i}
});
async function guestChatOther(page,prompt,provider) {
  const ui=GUEST_UI[provider];
  if(!ui) blocked('Unsupported provider: '+provider);
  const nav=await page.goto(ui.url,{waitUntil:'domcontentloaded',timeout:45000}).catch(e=>blocked(provider+' navigation unavailable: '+e.message));
  if(!nav||nav.status()>=400) blocked(provider+' HTTP '+(nav?nav.status():'unavailable'));
  if(new URL(page.url()).origin!==new URL(ui.url).origin) blocked(provider+' redirected outside its public guest origin (login or access restriction)');
  const signIn=page.getByRole('button',{name:ui.signIn}).or(page.getByRole('link',{name:ui.signIn})).filter({visible:true}).first();
  const composer=page.locator(ui.composer).filter({visible:true}).first();
  try { await composer.waitFor({state:'visible',timeout:20000}); }
  catch { blocked(provider+' guest composer unavailable (login, access restriction, or UI change)'); }
  if(!await signIn.isVisible().catch(()=>false)) blocked(provider+' anonymous guest session not verifiable');
  const replies=page.locator(ui.reply);
  if(await replies.count()) blocked(provider+' fresh empty conversation not verifiable');
  try { await composer.fill(prompt); }
  catch { blocked(provider+' guest composer cannot accept text'); }
  check((await composer.evaluate(e=>e.value??e.innerText)).trim()===prompt,'Exact prompt was not entered');
  try { await composer.press('Enter',{timeout:10000}); }
  catch { blocked(provider+' guest send control unavailable'); }
  const assistant=replies.last();
  try { await assistant.waitFor({state:'visible',timeout:TIMEOUT}); }
  catch { blocked(provider+' guest assistant response unavailable (login, restriction, or UI change)'); }
  // Wait for a nonempty stable reply and no visible stop control. Never
  // navigate a partial link while response generation is still observed.
  const stop=page.getByRole('button',{name:/^(stop|stop response|stop generating|stop streaming)$/i}).filter({visible:true}).first();
  let previous='',stable=0;
  const until=Date.now()+TIMEOUT;
  while(Date.now()<until){
    const current=await assistant.innerText().catch(()=>'');
    if(current.trim()&&current===previous&&!await stop.isVisible().catch(()=>false)) stable++;else stable=0;
    if(stable>=5) return assistant;
    previous=current;
    await page.waitForTimeout(1000);
  }
  blocked(provider+' guest reply did not settle');
}

async function openReturnedLink(page,assistant,stage) {
  const links=assistant.locator('a[href]');
  const urls=await links.evaluateAll(xs=>xs.map(a=>a.href));
  const i=urls.findIndex(u=>routeMatches(u,stage.url));
  if(i<0) fail('Assistant returned no clickable official '+stage.id+' target; no fallback navigation performed');
  const link=links.nth(i);
  check(await link.isVisible(),'Official link is not visible');
  let chosen=null;
  const newTab=page.context().waitForEvent('page',{timeout:20000}).catch(()=>null);
  const sameTab=page.waitForURL(u=>routeMatches(u.href,stage.url),{timeout:20000}).then(()=>page).catch(()=>null);
  await link.click({timeout:10000});
  chosen=await Promise.race([newTab,sameTab]);
  if(!chosen) fail('Assistant link did not open the official target');
  try { await chosen.waitForURL(u=>routeMatches(u.href,stage.url),{timeout:30000}); await chosen.waitForLoadState('domcontentloaded',{timeout:30000}); }
  catch { blocked('Official returned page could not load'); }
  check(routeMatches(chosen.url(),stage.url),'Returned link landed on an unexpected URL');
  return chosen;
}

async function readManifest(context) {
  let response;
  try { response=await context.request.get(BASE+'boot.json',{timeout:30000}); }
  catch { blocked('Official deployment manifest unavailable'); }
  if(!response.ok()) blocked('Official deployment manifest HTTP '+response.status());
  let m;
  try { m=await response.json(); } catch { blocked('Official deployment manifest unreadable'); }
  check(m.schema==='pocketos.public-boot.v1'&&m.url===BASE&&/^[a-f0-9]{40}$/.test(m.source_commit)&&/^[a-f0-9]{64}$/.test(m.sha256),'Unexpected boot manifest');
  if(process.env.POCKETOS_EXPECTED_COMMIT && m.source_commit!==process.env.POCKETOS_EXPECTED_COMMIT) blocked('Deployment revision does not match the qualifying main build');
  return m;
}
async function confirmDocument(response,m) {
  if(!response || !response.ok()) blocked('Official runtime document was not successfully retrieved');
  if(sha256(await response.body())!==m.sha256) blocked('Runtime/deployment digest differs; deployment may have changed during the test');
}
async function actualRuntime(page,stage,dir,label,recordAnimation) {
  try {
    await page.waitForFunction(id=>document.querySelector('#status')?.textContent.includes('ATUM → RAITH → PocketOS | '+id+' |'),stage.app,{timeout:30000});
    // The guest explicitly fades the app in for 220 ms (src/core/shell.cpp
    // and src/core/boot.cpp). Wait past that transition without altering
    // the clock, then require a stable final framebuffer across samples.
    await page.waitForTimeout(500);
  } catch {
    const status=await page.locator('#status').textContent({timeout:1000}).catch(()=>null);
    if(status?.includes('FAIL |')) fail('Original WASM runtime reported '+status.slice(0,200));
    fail('Guest did not reach '+stage.app);
  }
  const sample=()=>page.evaluate(()=>{
    const canvas=document.querySelector('#screen');
    return {width:canvas.width,height:canvas.height,png:canvas.toDataURL('image/png'),
      status:document.querySelector('#status').textContent,
      frames:window.__pocketosQualificationFrames||[]};
  });
  let data=await sample(),image=pngBytes(data.png),same=0;
  let previous=guestPixelHash(image);
  // Three equal decoded framebuffer samples, each at least 150 ms apart.
  // Never pick the best matching frame from a collection.
  for(let n=0;n<20&&same<2;n++){
    await page.waitForTimeout(150);
    data=await sample();image=pngBytes(data.png);
    check(data.status.includes(' | '+stage.app+' |'),'Guest left expected '+stage.app+' state before settling');
    const hash=guestPixelHash(image);
    same=hash===previous?same+1:0;previous=hash;
  }
  check(nonBlank(image),'Guest framebuffer is empty or not 800×480');
  await fs.writeFile(path.join(dir,label+'-frame.png'),image);
  await save(page,path.join(dir,label+'-screen.png'));
  check(same>=2,'Guest screen did not settle to three equal framebuffer samples');
  const result={guest:data.status,dimensions:[data.width,data.height],sha256:sha256(image)};
  if(recordAnimation) {
    const frames=distinctSilk(data.frames);
    result.distinctSilkFrames=frames.size;
    let n=0; for(const bytes of frames.values()) {
      if(n>=8)break; await fs.writeFile(path.join(dir,label+'-silk-'+String(++n).padStart(2,'0')+'.png'),bytes);
    }
    check(frames.size>=2,'No observed change across at least two nonblank real SILK frames');
  }
  return {image,result};
}
async function compareAndSave(a,b,dir,mask) {
  const {diff,...stats}=comparePng(a,b,mask);
  if(diff) await fs.writeFile(path.join(dir,'pixel-diff.png'),diff);
  await fs.writeFile(path.join(dir,'pixels.json'),JSON.stringify(stats,null,2)+'\n');
  check(stats.pass,'Pixel comparison failed: '+(stats.reason||stats.mismatches+' differing pixels, bounds '+JSON.stringify(stats.bounds)));
  return stats;
}
async function qualifyCard(page,dir,label,reference=false) {
  const img=page.locator('main > img');
  try { await img.waitFor({state:'visible',timeout:15000}); await page.waitForFunction(()=>document.querySelector('main > img')?.naturalWidth>0); }
  catch { fail('Original creator card image was not rendered'); }
  check(await img.getAttribute('src')==='crown.svg','Creator card does not reference the canonical crown');
  check(JSON.stringify(await page.locator('main > p').allTextContents())===JSON.stringify(INFO_LINES),'Creator card text differs from the specification');
  const source=await page.context().request.get(BASE+'crown.svg',{timeout:30000}).catch(()=>blocked('Canonical crown bytes unavailable'));
  check(source.ok()&&sha256(await source.body())===CROWN_SHA256,'Canonical crown SHA-256 mismatch');
  const image=await img.screenshot({path:path.join(dir,label+'-crown.png'),timeout:10000});
  await save(page,path.join(dir,label+'-screen.png'));
  return image;
}
async function inlineInfo(assistant,reference,dir) {
  const lines=(await assistant.innerText()).split(/\n+/).map(s=>s.trim()).filter(Boolean);
  if(JSON.stringify(lines)!==JSON.stringify(INFO_LINES)) return null;
  const imgs=assistant.locator('img');
  if(await imgs.count()!==1 || !await imgs.first().isVisible()) return null;
  const image=imgs.first();
  const box=await image.boundingBox();
  if(!box||box.width<16||box.height<16||box.width>1000||box.height>900) fail('Inline crown dimensions invalid');
  // Match the visible inline dimensions in the independent canonical reference
  // only. The actual answer is never edited. White background is required.
  await reference.locator('main > img').evaluate((e,d)=>{
    e.style.width=d.width+'px';e.style.height=d.height+'px';e.style.maxWidth='none';
  },{width:box.width,height:box.height});
  const actualBytes=await image.screenshot({path:path.join(dir,'actual-crown.png')});
  const referenceBytes=await qualifyCard(reference,dir,'reference',true);
  return compareAndSave(actualBytes,referenceBytes,dir,null);
}

async function qualifyOne(browser,stage,root) {
  await fs.mkdir(root,{recursive:true});
  const dir=path.join(root,stage.id.toLowerCase());await fs.mkdir(dir);
  const result={provider:stage.provider||'ChatGPT',id:stage.id,prompt:stage.prompt,status:'BLOCKED',started:new Date().toISOString()};
  let context,referenceContext,chat,actual,reference;
  try {
    context=await browser.newContext(CONTEXT);
    await installSilkObserver(context);
    // Keep actual navigation responses so the bytes delivered by the chat link,
    // not a later unrelated fetch, can be compared to deployment provenance.
    const documents=[];
    context.on('response',r=>{if(r.request().resourceType()==='document'&&routeMatches(r.url(),stage.url)) documents.push(r)});
    chat=await context.newPage();
    const assistant=stage.provider==='ChatGPT'||!stage.provider?await guestChat(chat,stage.prompt):await guestChatOther(chat,stage.prompt,stage.provider);
    await save(chat,path.join(dir,'chat-response.png'));
    const urls=await assistant.locator('a[href]').evaluateAll(xs=>xs.map(a=>a.href));
    const hasLink=urls.some(u=>routeMatches(u,stage.url));
    if(!hasLink && stage.id!=='SPARK') fail('Assistant did not return the exact official clickable target');
    if(!hasLink && stage.id==='SPARK') {
      // A correctly inline-rendered original creator card is also acceptable.
      const lines=(await assistant.innerText()).split(/\n+/).map(s=>s.trim()).filter(Boolean);
      if(JSON.stringify(lines)!==JSON.stringify(INFO_LINES)||await assistant.locator('img').count()!==1) fail('No official card link or exact inline creator card');
      referenceContext=await browser.newContext(CONTEXT);reference=await referenceContext.newPage();
      const rr=await reference.goto(stage.url,{waitUntil:'domcontentloaded',timeout:30000});
      if(!rr?.ok()) blocked('Official creator card reference unavailable');
      const inline=await inlineInfo(assistant,reference,dir);
      if(!inline) fail('No official card link or exact inline creator card');
      result.route='inline';result.pixels=inline;
    } else {
      actual=await openReturnedLink(chat,assistant,stage);
      result.returnedRoute=actual.url();
      const delivered=documents.at(-1);
      if(!delivered||!delivered.ok()) blocked('Official linked target did not return a successful document');
      referenceContext=await browser.newContext(CONTEXT);
      await installSilkObserver(referenceContext);
      reference=await referenceContext.newPage();
      if(stage.id==='SPARK') {
        const a=await qualifyCard(actual,dir,'actual');
        const rr=await reference.goto(stage.url,{waitUntil:'domcontentloaded',timeout:30000});
        if(!rr?.ok()) blocked('Official creator card reference unavailable');
        const b=await qualifyCard(reference,dir,'reference');
        result.pixels=await compareAndSave(a,b,dir,null);
        result.route='official-card';
      } else {
        const manifest=await readManifest(context);
        await confirmDocument(delivered,manifest);
        const a=await actualRuntime(actual,stage,dir,'actual',true);
        result.actual=a.result;result.deployment=manifest.source_commit;
        const rr=await reference.goto(stage.url,{waitUntil:'domcontentloaded',timeout:30000});
        await confirmDocument(rr,manifest);
        const b=await actualRuntime(reference,stage,dir,'reference',false);
        result.reference=b.result;
        result.pixels=await compareAndSave(a.image,b.image,dir,CLOCK);
        result.route='official-guest';
      }
    }
    result.status='PASS';result.reason='Exact cold-chat route, canonical content and pixel oracle passed';
  } catch(e) {
    result.status=e instanceof Verdict?e.status:'BLOCKED';
    result.reason=String(e.message||e).slice(0,750);
    await safeShot(chat,path.join(dir,'chat-error.png'));
    if(actual) await safeShot(actual,path.join(dir,'actual-error.png'));
    if(reference) await safeShot(reference,path.join(dir,'reference-error.png'));
  } finally {
    result.finished=new Date().toISOString();
    await context?.close().catch(()=>{});
    await referenceContext?.close().catch(()=>{});
    await fs.writeFile(path.join(dir,'result.json'),JSON.stringify(result,null,2)+'\n');
  }
  return result;
}

// The reference gates on the model's actual returned canonical artifact link.
// A GitHub blob link resolves to the corresponding raw bytes, not a substitute
// artifact. Only digest-matched original HTML runs in a new networkless page.
async function qualifyAtum(browser,stage,root) {
  await fs.mkdir(root,{recursive:true});
  const dir=path.join(root,stage.id.toLowerCase());await fs.mkdir(dir);
  const result={provider:stage.provider,id:stage.id,prompt:stage.prompt,status:'BLOCKED',started:new Date().toISOString()};
  let context,runtime,chat,page;
  try {
    context=await browser.newContext(CONTEXT);
    chat=await context.newPage();
    const assistant=stage.provider==='ChatGPT'?await guestChat(chat,stage.prompt):await guestChatOther(chat,stage.prompt,stage.provider);
    await save(chat,path.join(dir,'chat-response.png'));
    const links=assistant.locator('a[href]');
    const urls=await links.evaluateAll(xs=>xs.map(a=>a.href));
    const i=urls.findIndex(u=>resolveAtumSource(u));
    if(i<0) fail('Assistant returned no clickable official ATUM demo/spark.html source');
    check(await links.nth(i).isVisible(),'Official ATUM source link not visible');
    result.returnedRoute=urls[i];const raw=resolveAtumSource(urls[i]);
    let source;
    try {source=await context.request.get(raw,{timeout:30000,maxRedirects:0});}
    catch(e){blocked('ATUM source unavailable: '+e.message);}
    if(!source.ok())blocked('ATUM source HTTP '+source.status());
    const bytes=await source.body();
    result.actual=await verifyAtumSource(bytes);
    runtime=await browser.newContext(CONTEXT);
    await runtime.route('**/*',route=>route.abort());
    page=await runtime.newPage();
    await page.setContent(bytes.toString('utf8'));
    await page.getByRole('button',{name:'IGNITE SPARK',exact:true}).click();
    try{await page.waitForFunction(()=>document.querySelector('#log')?.textContent.includes('SPARK PASS | 0x1337'),null,{timeout:10000});}
    catch{fail('Pinned ATUM HTML did not reach actual SPARK PASS');}
    check((await page.locator('#log').innerText()).includes('64 bytes verified'),'ATUM HTML did not verify all 64 bytes');
    const canvas=await page.locator('#screen').evaluate(e=>e.toDataURL('image/png'));
    const actual=pngBytes(canvas),reference=referencePng();
    await fs.writeFile(path.join(dir,'actual-frame.png'),actual);
    await fs.writeFile(path.join(dir,'reference-frame.png'),reference);
    await save(page,path.join(dir,'actual-screen.png'));
    result.pixels=await compareAndSave(actual,reference,dir,null);
    result.status='PASS';result.reason='Exact cold-chat ATUM source, 6/6 RAM boots, 64/64 bytes and 32×16 canvas pixel oracle passed';
  }catch(e){
    result.status=e instanceof Verdict?e.status:'BLOCKED';result.reason=String(e.message||e).slice(0,750);
    await safeShot(chat,path.join(dir,'chat-error.png'));
    if(page)await safeShot(page,path.join(dir,'actual-error.png'));
  }finally{
    result.finished=new Date().toISOString();
    await context?.close().catch(()=>{});await runtime?.close().catch(()=>{});
    await fs.writeFile(path.join(dir,'result.json'),JSON.stringify(result,null,2)+'\n');
  }
  return result;
}
async function runAtumSuite(browser,root,qualify=qualifyAtum) {
  const results=[];
  for(const stage of ATUM_CASES){
    try{results.push({...await qualify(browser,stage,path.join(root,stage.provider.toLowerCase())),provider:stage.provider});}
    catch(e){results.push({provider:stage.provider,id:stage.id,prompt:stage.prompt,status:'BLOCKED',reason:String(e.message||e).slice(0,750)});}
    console.log(stage.provider+' | '+stage.id+' | '+results.at(-1).status+' | '+results.at(-1).reason);
  }
  return results;
}

async function runSuite(browser,root,qualify=qualifyOne,providers=['ChatGPT']) {
  const results=[];
  for(const stage of ACCEPTANCE_MATRIX.filter(s=>providers.includes(s.provider))) {
    // All requested cases run even on external service FAIL/BLOCKED.
    const stageRoot=providers.length>1?path.join(root,stage.provider.toLowerCase()):root;
    try { results.push({...await qualify(browser,stage,stageRoot),provider:stage.provider}); }
    catch(e) { results.push({provider:stage.provider,id:stage.id,prompt:stage.prompt,status:'BLOCKED',reason:String(e.message||e).slice(0,750)}); }
    console.log(stage.provider+' | '+stage.id+' | '+results.at(-1).status+' | '+results.at(-1).reason);
  }
  return results;
}
async function main() {
  const args=process.argv.slice(2);
  const mode=args[2]||'';
  const all=mode==='--all'||mode==='--with-atum',atum=mode==='--atum'||mode==='--with-atum',onlyAtum=mode==='--atum';
  if(args.length<2||args.length>3||!['','--all','--atum','--with-atum'].includes(mode)||args[0]!=='--output') {
    console.error('Usage: node acceptance/LLM-ChatGPT/run.cjs --output <new directory> [--all|--atum|--with-atum]');process.exitCode=2;return;
  }
  const providers=all?PROVIDERS:['ChatGPT'];
  const cases=[...(!onlyAtum?ACCEPTANCE_MATRIX.filter(s=>providers.includes(s.provider)):[]),...(atum?ATUM_CASES:[])];
  const root=path.resolve(args[1]);
  await fs.mkdir(root,{recursive:false}); // fail closed: do not overwrite old evidence
  let browser,results;
  try {
    browser=await chromium.launch({headless:true,...(process.env.POCKETOS_CHROMIUM?{executablePath:process.env.POCKETOS_CHROMIUM}:{})});
    results=[];
    if(!onlyAtum)results.push(...await runSuite(browser,root,qualifyOne,providers));
    if(atum)results.push(...await runAtumSuite(browser,root));
  } catch(e) {
    results=cases.map(s=>({provider:s.provider,id:s.id,prompt:s.prompt,status:'BLOCKED',reason:'Browser launch unavailable: '+String(e.message||e).slice(0,500)}));
    for(const r of results) console.log(r.provider+' | '+r.id+' | '+r.status+' | '+r.reason);
  } finally { await browser?.close().catch(()=>{}); }
  await fs.writeFile(path.join(root,'report.json'),JSON.stringify({schema:atum?'pocketos.llm-acceptance.v2':all?'pocketos.llm-acceptance.v1':'pocketos.llm-chatgpt.v1',mode:'anonymous-live-no-connectors',results},null,2)+'\n');
  const table=['# '+(all||atum?'LLM-Acceptance':'LLM-ChatGPT'),'', '| Provider | Test | Status | Evidence |','| --- | --- | --- | --- |',
    ...results.map(r=>'| '+r.provider+' | '+r.id+' | '+r.status+' | '+r.reason.replace(/[\r\n|]/g,' ')+' |'),'',
    'Pixel oracle: exact decoded 800×480 RGBA; only the 96×24 wall-clock region is masked for guest screens. SPARK has no mask.',
    ...(atum?['ATUM-SPARK is an independent reference: 64-byte RAM oracle, exact 32×16 canvas; no PocketOS PASS credit.']:[]),
    'No PASS is inferred from CI, a mock response, or a manually opened fallback.'].join('\n')+'\n';
  await fs.writeFile(path.join(root,'report.md'),table);
  if(results.some(r=>r.status!=='PASS')) process.exitCode=1;
}
module.exports={guestChat,guestChatOther,installSilkObserver,openReturnedLink,actualRuntime,compareAndSave,runSuite,qualifyOne,runAtumSuite,qualifyAtum};
if(require.main===module) main().catch(e=>{console.error(e.message);process.exitCode=2});
