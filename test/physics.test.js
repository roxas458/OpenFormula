const {test}=require('node:test');
const assert=require('node:assert/strict');
const fs=require('node:fs');
const vm=require('node:vm');
const html=fs.readFileSync('index.html','utf8');
test('inline scripts parse',()=>{for(const m of html.matchAll(/<script(?:\s[^>]*)?>([\s\S]*?)<\/script>/g))new vm.Script(m[1]);});
const source=html.slice(html.indexOf('  tyreCapacity(c) {'),html.indexOf('  go() { this.phase'));
const model=vm.runInNewContext('({'+source.replace(/\n  updateWheels/,' ,\n  updateWheels')+'})',{clamp:(v,a,b)=>Math.max(a,Math.min(b,v)),lerp:(a,b,t)=>a+(b-a)*t});
function car(){return {v:65,longG:-2,latG:2,wheels:Array.from({length:4},()=>({load:1,temp:90,wear:0,travel:0,velocity:0})),compound:1,bodyRoll:0,bodyPitch:0,fuel:12,brakeTemp:250,brake:1,throttle:0,locked:0.5};}
test('wheel load transfer, fuel and finite suspension',()=>{const c=car();const initial=model.tyreCapacity(c);for(let i=0;i<120;i++)model.updateWheels(c,1/60);assert.ok(c.wheels[0].load>c.wheels[2].load);assert.ok(c.fuel<12);assert.ok(c.wheels.every(w=>Number.isFinite(w.travel)&&w.wear>0));assert.ok(model.tyreCapacity(c)<initial);});
