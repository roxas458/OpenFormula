const {test}=require('node:test');
const assert=require('node:assert/strict');
const fs=require('node:fs');
const vm=require('node:vm');
const html=fs.readFileSync('index.html','utf8');
test('inline scripts parse',()=>{for(const m of html.matchAll(/<script(?:\s[^>]*)?>([\s\S]*?)<\/script>/g))new vm.Script(m[1]);});
const source=html.slice(html.indexOf('  aeroState(c) {'),html.indexOf('  go() { this.phase'));
const model=vm.runInNewContext('({'+source.replace(/\n  (tyreCapacity|updateWheels)/g,',\n  $1')+'})',{clamp:(v,a,b)=>Math.max(a,Math.min(b,v)),lerp:(a,b,t)=>a+(b-a)*t});
function car(){return {v:65,longG:-2,latG:2,wheels:Array.from({length:4},()=>({load:1,temp:90,wear:0,travel:0,velocity:0})),compound:1,bodyRoll:0,bodyPitch:0,fuel:12,brakeTemp:250,brake:1,throttle:0,locked:0.5};}
test('wheel load transfer, fuel and finite suspension',()=>{const c=car();const initial=model.tyreCapacity(c);for(let i=0;i<120;i++)model.updateWheels(c,1/60);assert.ok(c.wheels[0].load>c.wheels[2].load);assert.ok(c.fuel<12);assert.ok(c.wheels.every(w=>Number.isFinite(w.travel)&&w.wear>0));assert.ok(model.tyreCapacity(c)<initial);});

test('aero grows with speed and wake reduces front load',()=>{const c={v:40,total:0,d:0,rideHeight:0.045};const low=model.aeroState(c);c.v=80;const high=model.aeroState(c);assert.ok(high.front>low.front*3.9);model.cars=[c,{total:10,d:0}];assert.ok(model.aeroState(c).front<high.front);model.cars=[];c.rideHeight=0.01;assert.ok(model.aeroState(c).front<high.front);});

const powerSource=html.slice(html.indexOf('  powertrain(c,'),html.indexOf('  gearbox(c,'));
const hybrid=vm.runInNewContext('({'+powerSource+'})',{clamp:(v,a,b)=>Math.max(a,Math.min(b,v)),lerp:(a,b,t)=>a+(b-a)*t});
test('hybrid deployment and regeneration conserve bounded battery state',()=>{const c={v:70,rpm:10000,turbo:0,engineTemp:90,engineDamage:0,ers:0.5,energyMode:2,fuel:20,power:1,shiftTimer:0,boost:true};const p=hybrid.powertrain(c,1,0,1);assert.ok(p>0&&c.ers<0.5&&c.electricKW<=350);const before=c.ers;hybrid.powertrain(c,0,1,1);assert.ok(c.ers>before&&c.ers<=1);c.fuel=0;assert.equal(hybrid.powertrain(c,1,0,1),0);});

const yawSource=html.slice(html.indexOf('  integrateYaw(c,'),html.indexOf('  project(c, dt) {'));
const handling=vm.runInNewContext('({'+yawSource+'})',{clamp:(v,a,b)=>Math.max(a,Math.min(b,v))});
test('yaw responds progressively and remains bounded',()=>{const c={v:50,fuel:20,yawRate:0,h:0};handling.integrateYaw(c,0.01,20,1/120);assert.ok(c.yawRate<0&&c.yawRate>-0.5);for(let i=0;i<240;i++)handling.integrateYaw(c,0.01,20,1/120);assert.ok(Math.abs(c.yawRate+0.5)<0.01);c.v=0;for(let i=0;i<120;i++)handling.integrateYaw(c,0,20,1/120);assert.ok(Math.abs(c.yawRate)<0.01);});

const measureSource=html.slice(html.indexOf('  measure(c,dt) {'),html.indexOf('  progress(c) {'));
const telemetry=vm.runInNewContext('({'+measureSource+'})');
test('sector crossings and lap consumption',()=>{telemetry.track={L:300};telemetry.sectorBest=[0,0,0];const c={v:0,total:-1,fuel:10,electricKW:100,brake:0};telemetry.raceTime=0;telemetry.measure(c,0);for(let i=1;i<=31;i++){telemetry.raceTime=i;c.total=i*10-1;c.v=10;c.fuel-=0.01;telemetry.measure(c,1);}assert.ok(c.telemetry.last);assert.ok(c.telemetry.last.sectors.every(x=>Math.abs(x-10)<0.001));assert.ok(telemetry.sectorBest.every(x=>x>0));assert.ok(c.telemetry.last.fuel>0);});
test('acceleration threshold interpolation',()=>{telemetry.track={L:3000};telemetry.sectorBest=[0,0,0];const c={v:0,total:0,fuel:10,electricKW:0,brake:0};telemetry.raceTime=0;telemetry.measure(c,0);telemetry.raceTime=4;c.v=120/3.6;c.total=60;telemetry.measure(c,4);assert.ok(Math.abs(c.telemetry.accel[0]-10/3)<0.001);});
