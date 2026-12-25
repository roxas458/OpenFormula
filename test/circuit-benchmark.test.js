const {test}=require('node:test');
const assert=require('node:assert/strict');
const fs=require('node:fs');
const vm=require('node:vm');
const scripts=[...fs.readFileSync('index.html','utf8').matchAll(/<script(?:\s[^>]*)?>([\s\S]*?)<\/script>/g)].map(m=>m[1]);
const ctx=vm.createContext({});
for(const i of [0,1,2,7])vm.runInContext(scripts[i],ctx);
test('all ten circuits and 22-car simulation',()=>{
 const rows=vm.runInContext(`TRACKS.map(def=>{const t=buildTrack(def);const r=new Race(t,{players:[],laps:2,seed:42,diff:'pro',grid:'pace'});const start=Date.now();for(let i=0;i<1200;i++)r.step(1/120,[]);return {id:def.id,length:t.L,expected:def.km*1000,gap:t.layout.gap,zones:t.brakingZones.length,ms:Date.now()-start,cars:r.cars.length,finite:r.cars.every(c=>[c.v,c.x,c.z,c.fuel].every(Number.isFinite)),max:Math.max(...r.cars.map(c=>c.v))*3.6};})`,ctx);
 console.table(rows);assert.equal(rows.length,10);for(const r of rows){assert.ok(Math.abs(r.length-r.expected)<0.01);assert.ok(r.gap<0.1);assert.equal(r.cars,22);assert.ok(r.finite&&r.zones>0&&r.max>100);}
});
test('aerodynamic drag grows quadratically and reduces in straight mode',()=>{assert.ok(vm.runInContext('aeroDrag(80)>aeroDrag(40)*3 && aeroDrag(80,true)<aeroDrag(80) && aeroDrag(80,false,true)<aeroDrag(80)',ctx));});

test('surface grip and procedural track properties',()=>{assert.ok(vm.runInContext(`TRACKS.every(def=>{const t=buildTrack(def),r=new Race(t,{players:[],laps:1,seed:42});const c={s:0,d:t.lineAt(0)};const base=r.surfaceGrip(c);r.rubber[0]=1;const changed=r.surfaceGrip(c);return t.bank.every(Number.isFinite)&&t.bump.every(Number.isFinite)&&t.kerbType.some(x=>x>0)&&t.kerbType.every((x,i)=>{let k=0;for(let j=-6;j<=6;j++)k=Math.max(k,Math.abs(t.K[(i+j+t.N)%t.N]));return x===(k>0.018?2:k>1/190?1:0);})&&(def.wet?changed<base:changed>base);})`,ctx));});

test('mechanical damage reduces aerodynamic and tyre capacity',()=>{assert.ok(vm.runInContext(`(()=>{const r=new Race(buildTrack(TRACKS[0]),{players:[],laps:1,seed:42});const c=r.cars[0];c.v=70;const aero=r.aeroState(c),grip=r.tyreCapacity(c);c.rearDamage=1;c.floorDamage=1;c.wheels[0].puncture=1;return r.aeroState(c).rear<aero.rear&&r.tyreCapacity(c)<grip&&Object.values(r.snapshot().c).every(a=>a.length>=78&&a.every(Number.isFinite));})()`,ctx));});

test('pit service replaces tyres and front wing on every circuit',()=>{assert.ok(vm.runInContext(`TRACKS.every(def=>{const r=new Race(buildTrack(def),{players:[],laps:3,seed:42});const c=r.cars[0];c.s=r.track.L*.9;c.total=c.s;c.v=60;c.pitRequest=true;c.wingDamage=.4;c.wheels[0].puncture=1;for(let i=0;i<6000;i++){r.pitStep(c,{},1/120);if(c.pitCount&&!c.pitPhase)break;}return c.pitCount===1&&!c.pitPhase&&c.wingDamage===0&&c.wheels.every(w=>w.wear===0&&w.puncture===0)&&Number.isFinite(c.v);})`,ctx));});
