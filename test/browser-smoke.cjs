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
  await page.locator('#next').click();
  await page.locator('.track').first().waitFor();
  await page.screenshot({path:'browser-artifacts/setup.png'});
  await page.evaluate(()=>{const cfg=App.debug.raceCfg([{driver:App.debug.settings.driver}]);App.debug.startRace(cfg);});
  await page.waitForFunction(()=>App.debug.mode==='race',{},{timeout:90000});
  await page.waitForTimeout(3000);
  await page.screenshot({path:'browser-artifacts/race.png'});
  assert.equal(await page.evaluate(()=>App.debug.race.cars.length),22);
  assert.deepEqual(errors,[]);
 }finally{if(browser)await browser.close();server.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
