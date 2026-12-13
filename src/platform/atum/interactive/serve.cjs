// Read-only loopback delivery for the interactive PocketOS candidate.
const http=require('node:http');
const fs=require('node:fs');
const path=require('node:path');
function createServer({html,pkg,onRequest=()=>{}}){
 return http.createServer((req,res)=>{
  res.setHeader('Cache-Control','no-store');
  res.setHeader('X-Content-Type-Options','nosniff');
  const host=req.headers.host||'';
  if(!/^(127\.0\.0\.1|localhost)(:[0-9]+)?$/.test(host)){res.writeHead(403).end();return;}
  if(req.method!=='GET'){res.writeHead(405,{'Allow':'GET'}).end();return;}
  if(req.url==='/'||req.url==='/pocketos.html'){res.writeHead(200,{'Content-Type':'text/html; charset=utf-8'}).end(html);return;}
  if(req.url==='/pocketos-api/hello.pos'){onRequest(req.url);res.writeHead(200,{'Content-Type':'text/plain; charset=utf-8'}).end(pkg);return;}
  if(req.url?.startsWith('/pocketos-api/')){onRequest(req.url);res.writeHead(501,{'Content-Type':'text/plain'}).end('Endpoint not configured');return;}
  res.writeHead(404).end();
 });
}
if(require.main===module){
 const html=fs.readFileSync(process.argv[2]||path.join(__dirname,'pocketos.html'));
 const pkg=fs.readFileSync(process.argv[3]||path.join(__dirname,'hello.pos'));
 const port=Number(process.argv[4]||8080);
 if(!Number.isInteger(port)||port<1||port>65535)throw Error('Invalid port');
 if(!pkg.length||pkg.length>768||pkg.includes(0))throw Error('Invalid package size or bytes');
 const server=createServer({html,pkg});
 server.listen(port,'127.0.0.1',()=>console.log('Open http://127.0.0.1:'+port+'/pocketos.html'));
}
module.exports={createServer};
