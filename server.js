const http=require('node:http');
const {WebSocketServer,WebSocket}=require('ws');
const {randomBytes}=require('node:crypto');
const rooms=new Map();
const server=http.createServer((req,res)=>{res.writeHead(200,{'Content-Type':'text/plain'});res.end('OpenFormula multiplayer');});
const wss=new WebSocketServer({server,maxPayload:65536});
function broadcast(room){const data=JSON.stringify({type:'peers',peers:[...room.members.values()].map(m=>({peer:m.id,presence:m.presence}))});for(const m of room.members.values())if(m.ws?.readyState===WebSocket.OPEN&&m.ws.bufferedAmount<262144)m.ws.send(data);}
wss.on('connection',ws=>{
let room,member;let count=0;let since=Date.now();
ws.on('error',()=>{});
ws.on('message',raw=>{
if(Date.now()-since>1000){since=Date.now();count=0;}if(++count>80)return ws.close(1008,'Rate limit');
let msg;try{msg=JSON.parse(raw);}catch{return;}if(!msg||typeof msg!=='object')return;
if(msg.type==='ping'){ws.send(JSON.stringify({type:'pong',t:msg.t}));return;}
if(!member){
if(msg.type==='resume'){room=rooms.get(String(msg.code).toUpperCase());const saved=room&&[...room.members.values()].find(m=>m.token===msg.token);if(!saved||saved.ws?.readyState===WebSocket.OPEN){ws.send(JSON.stringify({type:'error',message:'Session expired'}));return;}member=saved;clearTimeout(member.expiry);member.ws=ws;ws.send(JSON.stringify({type:'welcome',code:room.code,id:member.id,token:member.token}));broadcast(room);return;}
if(msg.type==='create'){if(rooms.size>=1000)return ws.close(1013,'Server full');let code;do{code=randomBytes(3).toString('hex').toUpperCase();}while(rooms.has(code));room={code,members:new Map()};rooms.set(code,room);}
else if(msg.type==='join'){room=rooms.get(String(msg.code).toUpperCase());if(!room){ws.send(JSON.stringify({type:'error',message:'Room not found'}));return;}}
else return;
if(room.members.size>=2){ws.send(JSON.stringify({type:'error',message:'Room full'}));return;}
member={id:randomBytes(12).toString('hex'),ws,token:randomBytes(24).toString('hex'),presence:{g:'five-lights'}};room.members.set(member.id,member);ws.send(JSON.stringify({type:'welcome',code:room.code,id:member.id,token:member.token}));broadcast(room);return;
}
if(member.ws!==ws)return;
if(msg.type==='leave'){room.members.delete(member.id);member=null;if(!room.members.size)rooms.delete(room.code);else broadcast(room);ws.close();return;}
if(msg.type==='presence'&&msg.patch&&typeof msg.patch==='object'&&!Array.isArray(msg.patch)){for(const key of ['role','to','st','start','res','cfg','ready'])if(Object.hasOwn(msg.patch,key))member.presence[key]=msg.patch[key];broadcast(room);}
});
ws.on('close',()=>{if(!member||member.ws!==ws)return;const saved=member; saved.ws=null;saved.expiry=setTimeout(()=>{if(saved.ws)return;room.members.delete(saved.id);if(!room.members.size)rooms.delete(room.code);else broadcast(room);},60000);});
});
server.listen(process.env.PORT||3000,'0.0.0.0');
