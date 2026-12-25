const {test}=require('node:test');
const assert=require('node:assert/strict');
const {spawn}=require('node:child_process');
const WebSocket=require('ws');
const {once}=require('node:events');
test('two clients exchange state and resume identity', {timeout:20000}, async()=>{
 const port=19387;
 const server=spawn(process.execPath,['server.js'],{env:{...process.env,PORT:String(port)},stdio:'ignore'});
 const sockets=[];
 async function connect(){
  const ws=new WebSocket('ws://127.0.0.1:'+port);sockets.push(ws);
  const queue=[];ws.on('message',raw=>queue.push(JSON.parse(raw)));
  await once(ws,'open');
  return {ws,send:m=>ws.send(JSON.stringify(m)),async take(predicate){for(let i=0;i<200;i++){const j=queue.findIndex(predicate);if(j>=0)return queue.splice(j,1)[0];await new Promise(r=>setTimeout(r,20));}throw Error('Message timeout');}};
 }
 try{
  await new Promise(r=>setTimeout(r,700));
  const a=await connect();a.send({type:'create'});const host=await a.take(m=>m.type==='welcome');
  const b=await connect();b.send({type:'join',code:host.code});const guest=await b.take(m=>m.type==='welcome');
  assert.notEqual(host.id,guest.id);
  a.send({type:'presence',patch:{role:'host',st:{n:1,c:{car:[1,2,3,0,0,0,0.2,0.3]}}}});
  await b.take(m=>m.type==='peers'&&m.peers.some(p=>p.peer===host.id&&p.presence.st?.n===1));
  b.ws.close();await once(b.ws,'close');
  const c=await connect();c.send({type:'resume',code:host.code,token:guest.token});
  const resumed=await c.take(m=>m.type==='welcome');assert.equal(resumed.id,guest.id);
  await c.take(m=>m.type==='peers'&&m.peers.some(p=>p.peer===host.id&&p.presence.st?.n===1));
 }finally{for(const ws of sockets)ws.terminate();server.kill();}
});
