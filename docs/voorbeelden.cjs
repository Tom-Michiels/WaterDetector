// Regenerate examples from the actual embedded HTML. No connection to a device.
const { chromium } = require('playwright-core');
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');

async function main() {
  const pageSource = fs.readFileSync(path.join(__dirname, '../gateway/main/index.html'), 'utf8');
  const browser = await chromium.launch({executablePath: process.env.CHROME, headless: true});
  try {
    const page = await browser.newPage({viewport: {width: 860, height: 900}, deviceScaleFactor: 1.5});
    const errors = [];
    page.on('pageerror', e => errors.push(e.message));
    const status = {sensor_status:'ok', low_pending:false, wifi_connected:true, wifi_fault:false,
      ssid:'Thuis', espnow_online:true, wifi_rssi:-61, rssi:-66, water_alarm:false,
      rise_enabled:false, rising:false, span_cm:100, trip_cm:15, reset_cm:10,
      empty_uv:152380, full_uv:506500, seq:0};
    function sample(mm) {
      status.level_mm = mm;
      status.water_alarm = mm >= 150;
      status.adc_mv = Math.round(status.empty_uv + (status.full_uv-status.empty_uv)*mm/1000)/1000;
      status.current_ma = Math.round(status.adc_mv*11470/470)/1000;
    }
    await page.route('**/*', route => {
      const url = new URL(route.request().url());
      if (url.hostname !== 'voorbeeld.invalid') return route.abort();
      if (url.pathname === '/') return route.fulfill({contentType:'text/html', body:pageSource});
      if (url.pathname === '/api/status') return route.fulfill({json:{...status,seq:++status.seq}});
      if (url.pathname === '/api/networks') return route.fulfill({json:{networks:[]}});
      if (url.pathname === '/api/config') return route.fulfill({json:{smtp_port:587,smtp_security:1}});
      return route.abort();
    });
    for (const [mm, image] of [[84,'peilvoorbeeld'],[200,'hoogwater']]) {
      sample(mm);
      await page.goto('http://voorbeeld.invalid/');
      await page.waitForFunction(mm=>document.getElementById('reading').innerText===(mm/10).toFixed(1).replace('.',',')+' cm',mm);
      assert.equal(await page.textContent('#state'), mm>=150 ? 'Hoog water' : 'Meting actief');
      assert.ok((await page.textContent('#limit')).includes('15 cm'));
      await page.click('#diagnostics > summary');
      assert.ok(!(await page.locator('body').innerText()).includes('%'));
      await page.locator('section').screenshot({path:path.join(__dirname,image+'.png'),animations:'disabled'});
    }
    await page.setViewportSize({width:390,height:900});
    await page.click('#alarm > summary');
    assert.equal(await page.locator('[name=rise_enabled]').isChecked(),false);
    assert.ok(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
    await page.locator('#alarm').screenshot({path:path.join(__dirname,'alarm.png'),animations:'disabled'});
    assert.deepEqual(errors,[]);
  } finally { await browser.close(); }
}
main().catch(e=>{console.error(e);process.exitCode=1;});
