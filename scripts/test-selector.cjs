// Real LVGL rendering and pointer input with a synthetic console and no inference.
const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const p=await browser.newPage()
    p.setDefaultTimeout(9000)
    const models=['google/gemini-test','openai/test','qwen/test'].map(id=>({id,name:id,category:'Prova'}))
    let model='muse',source='system',calls=0
    const errors=[]
    p.on('pageerror',e=>errors.push(e.message))
    await p.route('**/muse/**',route=>{
      const action=route.request().url().split('/muse/')[1]
      if(action==='status')return route.fulfill({json:{state:'offline'}})
      if(action==='cloud/info')return route.fulfill({json:{mac:'020000000009',model,models,source}})
      if(action==='cloud/choose'){
        ++calls
        model=route.request().postDataJSON().model
        return route.fulfill({json:{model}})
      }
      errors.push(action)
      return route.abort()
    })
    await p.goto('http://127.0.0.1:8765/#muse')
    const screen=p.locator('#screen')
    await p.waitForFunction(()=>document.querySelector('#provider').options.length===4)
    await p.waitForSelector('#screen[data-volume]')
    async function tap(x,y){
      const r=await screen.boundingBox()
      await p.mouse.click(r.x+x*r.width/466,r.y+y*r.height/466)
      for(let i=0;i<5;i++)await p.waitForResponse(r=>r.url().endsWith('/frame')&&r.ok())
    }
    await tap(379,377)
    if(process.env.POD_PREVIEW)await screen.screenshot({path:'.tools/selector-web.png'})
    await tap(343,356)
    await tap(233,153)
    await p.waitForFunction(()=>document.querySelector('#provider').value==='qwen/test')
    assert.equal(model,'qwen/test')
    await tap(379,377)
    await tap(123,356)
    await tap(233,153)
    await p.waitForFunction(()=>document.querySelector('#provider').value==='muse')
    assert.equal(calls,2)
    source='none'
    await tap(390,379)
    await tap(233,222)
    await tap(233,403)
    assert.equal(calls,2)
    assert.deepEqual(errors,[])
    console.log('Logo, paging, model switch, return to Muse and missing key OK')
  }finally{await browser.close()}
})()
