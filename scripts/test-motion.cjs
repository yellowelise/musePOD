// Live profile smoke test. Never sends a chat, saves media or opens the main chat.
const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const page=await browser.newPage()
    const errors=[]
    page.on('pageerror',e=>errors.push(e.message))
    await page.goto('http://127.0.0.1:8765/#muse')
    const loaded=()=>page.waitForFunction(()=>document.querySelector('#preview').options.length>=8&&
      document.querySelector('#avatarNote').textContent.includes('sincronizzate'),null,{timeout:45000})
    await loaded()
    assert(await page.locator('#museName').evaluate(e=>e.classList.contains('synced')))
    assert(!await page.isChecked('#watch'))
    await page.click('#motionOptions summary')
    assert.equal(await page.inputValue('#avatarSize'),'70')
    await page.focus('#avatarSize')
    await page.keyboard.press('ArrowLeft')
    await page.waitForRequest(r=>r.url().endsWith('/frame')&&r.headers()['x-muse-size']==='65')
    assert.equal(await page.textContent('#avatarPercent'),'65%')
    await page.reload()
    await loaded()
    assert.equal(await page.inputValue('#avatarSize'),'65')
    await page.locator('#motionOptions').evaluate(el=>el.open=true)
    await page.focus('#avatarSize')
    await page.keyboard.press('ArrowRight')
    await page.waitForRequest(r=>r.url().endsWith('/frame')&&r.headers()['x-muse-size']==='70')
    const sample=()=>page.evaluate(()=>{
      const pixels=document.querySelector('#screen').getContext('2d').getImageData(120,120,225,225).data
      let sum=0
      for(let i=0;i<pixels.length;i+=28)sum=(sum*31+pixels[i])|0
      return sum
    })
    const playing=kind=>page.waitForResponse(r=>r.url().endsWith('/frame')&&
        r.headers()['x-muse-motion']===kind,{timeout:7000})
    const kinds=await page.locator('#preview').evaluate(e=>Array.from(e.options,o=>o.value).filter(Boolean))
    for(const kind of kinds){
      await page.selectOption('#preview',kind)
      await playing(kind)
      await page.waitForTimeout(140)
      const before=await sample()
      await page.waitForTimeout(400)
      assert.notEqual(before,await sample(),kind)
    }
    console.log('Animated states verified:',kinds.length)
    await page.uncheck('#animate')
    await playing('still')
    await page.waitForTimeout(250)
    const fixed=await sample()
    await page.waitForTimeout(320)
    assert.equal(fixed,await sample())
    await page.check('#animate')
    await page.selectOption('#theme','light')
    await loaded()
    await playing('idle')
    await page.selectOption('#theme','dark')
    await loaded()
    await page.click('#refreshAvatar')
    await loaded()
    await page.uncheck('#personal')
    await playing('still')
    await page.check('#personal')
    await loaded()
    await page.setViewportSize({width:390,height:844})
    assert(await page.evaluate(()=>document.body.scrollWidth<=390))
    assert.deepEqual(errors,[])
    console.log('Still, light/dark, refresh, pixel and mobile OK')
  }finally{await browser.close()}
})()
