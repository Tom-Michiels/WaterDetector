// Simulate the ESP32-S3 API locally. No connection to a device.
const {chromium}=require('playwright-core'),fs=require('fs'),assert=require('node:assert/strict');
(async()=>{
const browser=await chromium.launch({executablePath:process.env.CHROME,headless:true});
try{
const p=await browser.newPage({viewport:{width:850,height:800}});
let status={sensor_status:'ok',wifi_connected:true,ssid:'Thuis',espnow_online:true,water_alarm:true,rssi:-62,level_mm:200,adc_mv:223.204,current_ma:5.45,span_cm:100,trip_cm:15,reset_cm:10,empty_uv:152380,full_uv:506500,seq:1},posted;
const errors=[];p.on('pageerror',err=>errors.push(err.message));
await p.route('**/*',async r=>{
 const path=new URL(r.request().url()).pathname;
 if(path==='/')return r.fulfill({contentType:'text/html',body:fs.readFileSync(require('node:path').join(__dirname, '../gateway/main/index.html'),'utf8')});
 if(path==='/api/level'){posted=Object.fromEntries(new URLSearchParams(r.request().postData()));for (const k in posted)status[k]=Number(posted[k]);return r.fulfill({body:'OK'})}
 status.seq++;
 await r.fulfill({json:(path==='/api/status')?status:(path==='/api/networks'?{networks:[]}:{smtp_port:587,smtp_security:1})});
});
await p.goto('http://test.invalid/');
await p.waitForFunction(()=>document.querySelector('#reading').textContent==='20,0 cm',null,{timeout:3000});
await p.locator('#alarm>summary').click();
await p.locator('#calbox>summary').click();
assert.ok(!(await p.locator('body').innerText()).includes('%'));
const box=p.locator('#levels [name=rise_enabled]');
assert.ok(!(await box.isChecked()));
await box.check();
assert.equal(await p.inputValue('[name=trip_cm]'),'15');
assert.equal(await p.inputValue('[name=reset_cm]'),'10');
await p.setViewportSize({width:370,height:810});
assert.ok(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
await p.fill('#reference','20'); await p.click('#calibrate');
await p.evaluate(s=>{for(let i=1;i<=10;i++)show({...s,seq:2*i})},status);
assert.equal(await p.inputValue('[name=full_mv]'),'506.5');
await p.fill('[name=trip_cm]','18');
await p.click('#levels button[type=submit]');
await p.waitForFunction(()=>document.querySelector('#levels output').textContent==='Opgeslagen.',null,{timeout:2500});
assert.deepEqual(posted,{rise_enabled:'1',span_cm:'100',trip_cm:'18',reset_cm:'10',empty_uv:'152380',full_uv:'506500'});
await box.uncheck();await p.click('#levels button[type=submit]');
await p.waitForFunction(()=>document.querySelector('#levels output').textContent==='Opgeslagen.');
assert.equal(posted.rise_enabled,'0');
await p.evaluate(s=>show({...s,rise_enabled:false,rising:true,water_alarm:false,low_pending:true}),status);
assert.equal(await p.textContent('#state'),'Meting actief');assert.equal(await p.textContent('#reading'),'20,0 cm');
assert.equal(await p.textContent('#note'),'Laatste geldige meting.');
await p.evaluate(s=>show({...s,rise_enabled:true,rising:true,water_alarm:false}),status);
assert.equal(await p.textContent('#state'),'Waterpeil stijgt');
await p.evaluate(s=>show({...s,water_alarm:true,low_pending:true}),status);
assert.equal(await p.textContent('#state'),'Hoog water');
await p.evaluate(s=>show({...s,sensor_status:'current_low',level_mm:null}),status);
assert.equal(await p.textContent('#state'),'Lusstroom te laag');
assert.equal(await p.textContent('#reading'),'—');
await p.fill('[name=reset_cm]','20');await p.click('#levels button[type=submit]');
assert.ok((await p.textContent('#levels output')).includes('Kies een lagere'));
await p.fill('[name=trip_cm]','8');await p.focus('[name=reset_cm]');
assert.equal(await p.inputValue('[name=reset_cm]'),'3');
await p.evaluate(()=>show({sensor_status:'offline'}));
assert.equal(await p.textContent('#reading'),'—');
const check=await p.evaluate(s=>{
 const out=[];
 const snapshot=()=>out.push([byId('network').textContent,byId('state').textContent,byId('reading').textContent,byId('wifiSignal').textContent,byId('radio').textContent]);
 const mock={...s,wifi_rssi:-73,rssi:-59,water_alarm:false};
 show(mock);snapshot();
 missingStatus(performance.now()-59000);snapshot();
 show(mock);snapshot();
 missingStatus(performance.now()-60000);
 return new Promise(resolve=>setTimeout(()=>{
   snapshot();show({...mock,water_alarm:true});missingStatus(performance.now()-60000);
   setTimeout(()=>{snapshot();show(mock);snapshot();resolve(out)},25);
 },25));
},status);
assert.equal(check[0][3],'-73 dBm');assert.equal(check[0][4],'-59 dBm');
assert.equal(check[1][1],'Wachten op meting');assert.equal(check[2][1],'Meting actief');
assert.equal(check[3][1],'Gateway niet bereikbaar');assert.equal(check[3][2],'—');
assert.equal(check[4][1],'Hoog water');assert.equal(check[4][2],'20,0 cm');
assert.equal(check[5][1],'Meting actief');
console.log('Wi-Fi timer, stale status, active water alarm, separate RSSI, recovery OK');
assert.deepEqual(errors,[]);
console.log('CM desktop, mobile, 20 cm calibration, adjustable thresholds, POST, validation and offline OK');
}finally{await browser.close()}
})().catch(err=>{console.error(err);process.exit(1)});
