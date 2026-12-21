// Read-only browser check. Do not log, screenshot or save the user's messages.
const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const page=await browser.newPage()
    const errors=[]
    page.on('pageerror',e=>errors.push(e.name))
    await page.goto('http://127.0.0.1:8765/#muse')
    await page.click('#openHistory',{timeout:8000})
    const entries=page.locator('#historyRows article')
    await entries.first().waitFor({timeout:15000})
    const count=await entries.count()
    assert(count>0&&count<=40)
    const atBottom=()=>page.locator('#historyScroll').evaluate(el=>el.scrollHeight-el.scrollTop-el.clientHeight<2)
    assert(await atBottom())
    if(await page.isVisible('#older')){
      await page.click('#older')
      await page.waitForFunction(n=>document.querySelectorAll('#historyRows article').length>n,count,{timeout:15000})
    }
    await page.fill('#historySearch','test-senza-risultati-'+Date.now())
    assert.equal(await entries.count(),0)
    await page.fill('#historySearch','')
    await page.click('#latest')
    assert(await atBottom())
    await page.setViewportSize({width:390,height:844})
    await page.click('#mainHistory')
    await entries.first().waitFor({timeout:15000})
    assert(await page.locator('#historyDialog').evaluate(el=>el.scrollWidth<=el.clientWidth))
    assert(await atBottom())
    assert.equal(await page.locator('#mainHistory').getAttribute('aria-pressed'),'true')
    await page.keyboard.press('Escape')
    await page.waitForFunction(()=>!document.querySelector('#historyRows').childElementCount)
    assert.deepEqual(errors,[])
    console.log('History, pagination, search, main chat, mobile and cleanup OK')
  }finally{await browser.close()}
})()
