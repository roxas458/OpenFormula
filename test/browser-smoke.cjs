const { chromium } = require('playwright');
const http = require('node:http');
const fs = require('node:fs');
const assert = require('node:assert/strict');
(async()=>{
 const server=http.createServer((req,res)=>{res.setHeader('Content-Type','text/html; charset=utf-8');res.end(fs.readFileSync('index.html'));});
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 let browser;
 try {
  browser=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
  const page=await browser.newPage({viewport:{width:1280,height:720}});
  const errors=[];page.on('pageerror',e=>errors.push(e.message));
  fs.mkdirSync('browser-artifacts',{recursive:true});
  await page.goto('http://127.0.0.1:'+server.address().port);
  await page.locator('.of-entry').first().waitFor({timeout:60000});
  await page.screenshot({path:'browser-artifacts/menu.png'});
  await page.locator('.of-entry').first().click();
  await page.locator('.drv').first().waitFor();
  assert.equal(await page.locator('.drv').count(),22);
  for(let i=0;i<22;i++){await page.locator('.drv').nth(i).click();assert.ok(await page.locator('.dp-age').innerText());assert.equal(await page.locator('.dp-compare-row').count(),4);}
  await page.screenshot({path:'browser-artifacts/driver-profile.png'});
  await page.locator('#next').click();
  await page.locator('.track').first().waitFor();
  await page.screenshot({path:'browser-artifacts/setup.png'});
  await page.evaluate(()=>{const cfg=App.debug.raceCfg([{driver:App.debug.settings.driver}]);App.debug.startRace(cfg);});
  await page.waitForFunction(()=>App.debug.mode==='race',{},{timeout:90000});
  await page.waitForTimeout(3000);
  await page.screenshot({path:'browser-artifacts/race.png'});
  assert.equal(await page.evaluate(()=>App.debug.race.cars.length),22);
  const benchmark=[];
  for(const quality of [0,1,2,3]){
    await page.evaluate(q=>{App.debug.settings.weatherQuality=q;const r=App.debug.race;r.weather.rain=.8;r.weather.target=.8;r.weather.cloud=.9;r.weather.meanWater=.7;r.weather.nextAt=99999;r.water.fill(.7);r.wet=true;},quality);
    await page.waitForTimeout(1000);
    const result=await page.evaluate(()=>new Promise(resolve=>{const samples=[];let last=performance.now();function tick(t){samples.push(t-last);last=t;if(samples.length<30)requestAnimationFrame(tick);else{samples.shift();const sorted=samples.slice().sort((a,b)=>a-b);resolve({fps:1000/(samples.reduce((a,b)=>a+b,0)/samples.length),p95:sorted[Math.ceil(sorted.length*.95)-1]});}}requestAnimationFrame(tick);}));
    benchmark.push({quality,...result});
    await page.screenshot({path:'browser-artifacts/weather-'+quality+'.png'});
  }
  fs.writeFileSync('browser-artifacts/weather-benchmark.json',JSON.stringify(benchmark,null,2));
  console.log('Weather benchmark',JSON.stringify(benchmark));
  assert.ok(benchmark.every(x=>Number.isFinite(x.fps)&&x.fps>0));
  assert.deepEqual(errors,[]);
 }finally{if(browser)await browser.close();server.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
