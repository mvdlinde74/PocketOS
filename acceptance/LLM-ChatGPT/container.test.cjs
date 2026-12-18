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
