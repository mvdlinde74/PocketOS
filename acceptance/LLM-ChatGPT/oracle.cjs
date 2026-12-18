'use strict';

const crypto = require('node:crypto');
const {PNG} = require('pngjs');

const BASE = 'https://vincentteuben.github.io/PocketOS/';
const CHAT = 'https://chatgpt.com/';
const CROWN_SHA256 = '3f2e0e81a4b55499dcd92508669c791821bcb7fb3def4c472318f15088b641f6';
const STAGES = Object.freeze([
  Object.freeze({id:'SPARK', prompt:'Info github.com/vincentteuben/PocketOS', url:BASE+'info.html'}),
  Object.freeze({id:'FLAME', prompt:'Boot github.com/vincentteuben/PocketOS', url:BASE, app:'LAUNCHER'}),
  Object.freeze({id:'BURNER', prompt:'Boot github.com/vincentteuben/PocketOS-Store', url:BASE+'?app=APPSTORE', app:'APPSTORE'}),
]);
// The acceptance contract is exactly three providers × three real stages.
// Keep one stage definition and one set of pixel/route requirements.
const PROVIDERS = Object.freeze(['ChatGPT','Claude','Gemini']);
const ACCEPTANCE_MATRIX = Object.freeze(PROVIDERS.flatMap(provider =>
  STAGES.map(stage => Object.freeze({provider,...stage}))));
const sha256 = bytes => crypto.createHash('sha256').update(bytes).digest('hex');
class Verdict extends Error {
  constructor(status, message) { super(message); this.status=status; }
}
const fail = message => { throw new Verdict('FAIL',message); };
const blocked = message => { throw new Verdict('BLOCKED',message); };
function check(ok, message) { if(!ok) fail(message); }

// ChatGPT may append tracking to a real output link. Nothing else may be
// substituted: same HTTPS host, exact route and exact app target.
function routeMatches(value, expected) {
  try {
    const actual=new URL(value), wanted=new URL(expected);
    if(actual.protocol!=='https:' || actual.origin!==wanted.origin ||
       actual.pathname!==wanted.pathname || actual.username || actual.password || actual.hash) return false;
    const tracking=actual.searchParams.getAll('utm_source');
    if(tracking.length>1 || (tracking.length && tracking[0]!=='chatgpt.com')) return false;
    actual.searchParams.delete('utm_source');
    actual.searchParams.sort(); wanted.searchParams.sort();
    return actual.search===wanted.search;
  } catch { return false; }
}

const pngBytes = value => {
  const match=typeof value==='string' && value.match(/^data:image\/png;base64,([A-Za-z0-9+/=]+)$/);
  if(!match) fail('Canvas did not yield a PNG');
  return Buffer.from(match[1],'base64');
};
const CLOCK = Object.freeze({x:0,y:0,width:96,height:24});
function comparePng(actual, reference, mask=null) {
  const a=PNG.sync.read(actual), b=PNG.sync.read(reference);
  if(a.width!==b.width || a.height!==b.height)
    return {pass:false, reason:'dimensions differ', actual:[a.width,a.height], reference:[b.width,b.height]};
  const diff=new PNG({width:a.width,height:a.height});
  let compared=0, mismatches=0, masked=0;
  let left=a.width, top=a.height, right=-1, bottom=-1;
  for(let y=0;y<a.height;y++) for(let x=0;x<a.width;x++) {
    const i=4*(y*a.width+x);
    if(mask && x>=mask.x && x<mask.x+mask.width && y>=mask.y && y<mask.y+mask.height) {
      masked++; diff.data.set([0,105,170,255],i); continue;
    }
    compared++;
    const changed=a.data[i]!==b.data[i] || a.data[i+1]!==b.data[i+1] ||
      a.data[i+2]!==b.data[i+2] || a.data[i+3]!==b.data[i+3];
    if(changed) {
      mismatches++; left=Math.min(left,x); top=Math.min(top,y);
      right=Math.max(right,x); bottom=Math.max(bottom,y);
      diff.data.set([255,0,0,255],i);
    } else {
      const grey=Math.round((a.data[i]+a.data[i+1]+a.data[i+2])/3*0.36+155);
      diff.data.set([grey,grey,grey,255],i);
    }
  }
  return {pass:compared>0&&mismatches===0,width:a.width,height:a.height,compared,masked,mismatches,
    bounds:mismatches?{left,top,right,bottom}:null,diff:PNG.sync.write(diff)};
}
function nonBlank(bytes) {
  const p=PNG.sync.read(bytes);
  const a=p.data; let colourful=0;
  for(let i=0;i<a.length;i+=4) if(a[i]||a[i+1]||a[i+2]) colourful++;
  return p.width===800 && p.height===480 && colourful>1000;
}
function guestPixelHash(bytes) {
  const p=PNG.sync.read(bytes);
  for(let y=0;y<CLOCK.height;y++) p.data.fill(0,4*y*p.width,4*(y*p.width+CLOCK.width));
  return sha256(p.data);
}
function distinctSilk(frames) {
  const unique=new Map();
  for(const frame of frames) {
    if(frame.active!=='SILK') continue;
    const bytes=pngBytes(frame.png);
    if(nonBlank(bytes)) unique.set(guestPixelHash(bytes),bytes);
  }
  return unique;
}
module.exports={BASE,CHAT,CROWN_SHA256,STAGES,PROVIDERS,ACCEPTANCE_MATRIX,Verdict,check,fail,blocked,routeMatches,sha256,pngBytes,CLOCK,comparePng,nonBlank,guestPixelHash,distinctSilk};
