// Real Chromium acceptance against the generated HTML, not a DOM double.
const assert=require('node:assert/strict');
const fs=require('node:fs');
const http=require('node:http');
const {chromium}=require('playwright');
const html=fs.readFileSync(process.argv[2]);
const pkg=fs.readFileSync('packages/hello.pos');
const calls=[];
const server=http.createServer((req,res)=>{
 if(req.method!=='GET'){res.writeHead(405).end();return;}
 if(req.url==='/pocketos.html'){res.writeHead(200,{'Content-Type':'text/html; charset=utf-8'}).end(html);return;}
 if(req.url==='/pocketos-api/hello.pos'){calls.push(req.url);res.writeHead(200,{'Content-Type':'text/plain'}).end(pkg);return;}
 if(req.url?.startsWith('/pocketos-api/')){calls.push(req.url);res.writeHead(501).end();return;}
 res.writeHead(404).end();
});
(async()=>{
 let browser;
 try{
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 browser=await chromium.launch({headless:true});
 const page=await browser.newPage({viewport:{width:1000,height:950}});
 const errors=[];page.on('pageerror',e=>errors.push(e.message));
 const url='http://127.0.0.1:'+server.address().port+'/pocketos.html';
 const status=page.locator('#status');
 const waitApp=id=>page.waitForFunction(id=>document.querySelector('#status').textContent.includes(' | '+id+' | 31 apps'),id,{timeout:30000});
 const launch=async id=>{await page.locator('#command').fill('app launch '+id);await page.locator('#submit').click();await waitApp(id);};
 const click=async(x,y)=>{const canvas=page.locator('#screen');await canvas.scrollIntoViewIfNeeded();const b=await canvas.boundingBox();await page.mouse.click(b.x+x*b.width/800,b.y+y*b.height/480,{delay:100});};
 const read=key=>page.evaluate(k=>localStorage.getItem('pocketos.interactive.v1:apps/'+k),key);
 await page.goto(url);await page.locator('#start').click();await waitApp('LAUNCHER');
 await page.waitForFunction(()=>/PCM frames queued: [1-9][0-9]*/.test(document.querySelector('#audioStatus').textContent),null,{timeout:15000});
 await click(400,120);await waitApp('CORE');
 await launch('APPSTORE');await click(400,250);await page.waitForTimeout(500);
 assert.equal(calls.length,0,'HTTP must be disabled initially');
 await page.locator('#http').click();await click(400,250);
 await page.waitForFunction(()=>localStorage.getItem('pocketos.interactive.v1:apps/hello.pos')!==null,null,{timeout:15000});
 assert.deepEqual(Buffer.from(await read('hello.pos'),'base64'),pkg);
 assert.deepEqual(calls,['/pocketos-api/hello.pos']);
 await page.locator('#pause').click();const paused=await status.textContent();await page.waitForTimeout(250);assert.equal(await status.textContent(),paused);await page.locator('#pause').click();
 await page.locator('#start').click();await waitApp('LAUNCHER');assert.deepEqual(Buffer.from(await read('hello.pos'),'base64'),pkg);
 await page.reload();await page.locator('#start').click();await waitApp('LAUNCHER');assert.deepEqual(Buffer.from(await read('hello.pos'),'base64'),pkg);
 assert.deepEqual(errors,[]);
 console.log('Chromium PASS | actual generated HTML | user gesture PCM | canvas launcher | opt-in real local HTTP | localStorage reboot/reload | pause/resume');
 }finally{if(browser)await browser.close();await new Promise(resolve=>server.close(resolve));}
})().catch(e=>{console.error(e);process.exitCode=1;});
