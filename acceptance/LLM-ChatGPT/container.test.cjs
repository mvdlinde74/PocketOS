'use strict';
// Container smoke test: no live provider call, no qualification verdict.
// The CI invocation has --network=none; all test pages are local fixtures.
const test=require('node:test');
const assert=require('node:assert/strict');
const {chromium}=require('playwright');
const {PNG}=require('pngjs');
const {comparePng}=require('./oracle.cjs');

test('offline container smoke: real Chromium, isolated contexts and actual canvas screenshot',async()=>{
  const browser=await chromium.launch({headless:true});
  try {
    const a=await browser.newContext({viewport:{width:800,height:480},storageState:{cookies:[],origins:[]}});
    const b=await browser.newContext({viewport:{width:800,height:480},storageState:{cookies:[],origins:[]}});
    try {
      await a.addCookies([{name:'fixture',value:'only-a',url:'https://fixture.invalid/'}]);
      assert.equal((await a.cookies()).length,1);
      assert.equal((await b.cookies()).length,0);
      const capture=async context=>{
        const page=await context.newPage();
        await page.setContent('<style>body{margin:0}</style><canvas width="800" height="480"></canvas>');
        await page.evaluate(()=>{
          const canvas=document.querySelector('canvas'),ctx=canvas.getContext('2d');
          ctx.fillStyle='#1651a4';ctx.fillRect(0,0,800,480);
          ctx.fillStyle='#ffffff';ctx.fillRect(50,60,120,80);
        });
        const bytes=await page.locator('canvas').screenshot();
        const png=PNG.sync.read(bytes);
        assert.equal(png.width,800);assert.equal(png.height,480);
        assert.deepEqual([...png.data.subarray(0,4)],[22,81,164,255]);
        const i=(60*800+50)*4;
        assert.deepEqual([...png.data.subarray(i,i+4)],[255,255,255,255]);
        return bytes;
      };
      assert.equal(comparePng(await capture(a),await capture(b)).pass,true);
    } finally {await a.close();await b.close();}
  } finally {await browser.close();}
});

// This is synthetic local UI plumbing, never a service qualification.
test('offline fixture: exact guest prompt submitted once with Enter',async()=>{
  const {guestChat}=require('./run.cjs');
  const {CHAT,STAGES}=require('./oracle.cjs');
  const browser=await chromium.launch({headless:true});
  try {
    for(const stage of STAGES){
      const ctx=await browser.newContext({storageState:{cookies:[],origins:[]}});
      try{
        await ctx.route(CHAT,route=>route.fulfill({contentType:'text/html',body:
          '<button>Log in</button><textarea id="mobile-composer-prompt"></textarea><script>'+
          'const c=document.querySelector("textarea");c.addEventListener("keydown",e=>{'+
          'if(e.key!=="Enter")return;e.preventDefault();const a=document.createElement("article");'+
          'a.dataset.messageAuthorRole="assistant";a.textContent=c.value;document.body.append(a);c.value="";});'+
          '</script>'}));
        const page=await ctx.newPage();
        const answer=await guestChat(page,stage.prompt);
        assert.equal(await answer.innerText(),stage.prompt);
        assert.equal(await page.locator('[data-message-author-role="assistant"]').count(),1);
      }finally{await ctx.close();}
    }
  }finally{await browser.close();}
});

// Synthetic UI fixtures only. Never contact an external LLM in the offline job.
test('offline fixture: Claude and Gemini use one exact prompt, anonymous gate and distinct assistant node',async()=>{
  const {guestChatOther}=require('./run.cjs');
  const {STAGES}=require('./oracle.cjs');
  const browser=await chromium.launch({headless:true});
  try {
    for(const [provider,url,composer,reply] of [
      ['Claude','https://claude.ai/new','<div class="ProseMirror" contenteditable="true"></div>','<div class="font-claude-message"></div>'],
      ['Gemini','https://gemini.google.com/app','<rich-textarea><div contenteditable="true"></div></rich-textarea>','<model-response></model-response>']]) {
      const ctx=await browser.newContext({storageState:{cookies:[],origins:[]}});
      try {
        const body='<button>Sign in</button>'+composer+'<script>window.sent=0;const c=document.querySelector("[contenteditable]");c.addEventListener("keydown",e=>{if(e.key!=="Enter")return;e.preventDefault();window.sent++;const t=document.createElement("template");t.innerHTML='+JSON.stringify(reply)+';const a=t.content.firstElementChild;a.textContent=c.innerText;document.body.append(a);c.innerText=""})</script>';
        await ctx.route(url,route=>route.fulfill({contentType:'text/html',body}));
        const page=await ctx.newPage();
        const answer=await guestChatOther(page,STAGES[0].prompt,provider);
        assert.equal(await answer.innerText(),STAGES[0].prompt);
        assert.equal(await page.evaluate(()=>window.sent),1);
      }finally{await ctx.close();}
      const blockedContext=await browser.newContext({storageState:{cookies:[],origins:[]}});
      try {
        await blockedContext.route(url,route=>route.fulfill({status:403,contentType:'text/plain',body:'Access denied'}));
        const page=await blockedContext.newPage();
        await assert.rejects(guestChatOther(page,STAGES[0].prompt,provider),e=>e.status==='BLOCKED'&&e.message.includes('HTTP 403'));
      }finally{await blockedContext.close();}
    }
  }finally{await browser.close();}
});

// The original pinned ATUM bytes execute offline; never used as a fallback
// for a missing/mismatched link from a live provider.
test('offline ATUM control: real original SPARK HTML draws the exact 32×16 bitmap',async()=>{
  const fs=require('node:fs');
  const {verifyAtumSource,referencePng}=require('./atum-reference.cjs');
  const bytes=fs.readFileSync('acceptance/LLM-ChatGPT/atum-spark.fixture.html');
  await verifyAtumSource(bytes);
  const browser=await chromium.launch({headless:true});
  try {
    const ctx=await browser.newContext({storageState:{cookies:[],origins:[]}});
    try {
      await ctx.route('**/*',route=>route.abort());
      const page=await ctx.newPage();await page.setContent(bytes.toString('utf8'));
      await page.getByRole('button',{name:'IGNITE SPARK',exact:true}).click();
      await page.waitForFunction(()=>document.querySelector('#log')?.textContent.includes('SPARK PASS | 0x1337'));
      assert.match(await page.locator('#log').innerText(),/64 bytes verified/);
      const png=await page.locator('#screen').evaluate(e=>e.toDataURL('image/png'));
      assert.equal(comparePng(Buffer.from(png.split(',')[1],'base64'),referencePng()).pass,true);
    }finally{await ctx.close();}
  }finally{await browser.close();}
});
