// End-to-end test of a stationary finger over a timed answer in the web simulator.
const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const page=await browser.newPage({viewport:{width:1280,height:840}})
    const errors=[]
    page.on('pageerror',err=>errors.push(err.message))
    const frame=predicate=>page.waitForResponse(r=>r.url().endsWith('/frame')&&r.ok()&&
      predicate(r.headers()['x-pod-reply']==='1',r.request().postDataJSON()),{timeout:20000})
    const ready=frame(()=>true)
    await page.goto((process.env.MUSEPOD_URL||'http://127.0.0.1:8765')+'/#demo')
    await ready
    await page.fill('#reply','Risposta di prova')
    await page.keyboard.press('Tab')
    const visible=frame(active=>active)
    await page.keyboard.press('Space')
    await visible
    const box=await page.locator('#screen').boundingBox()
    await page.mouse.move(box.x+box.width/2,box.y+box.height*.65)
    // 40ms per frame. Hold after about 1.6s, across the 4.5s deadline.
    let before=0,held=0,remaining=0
    await frame(active=>active&&++before>=40)
    const down=frame((active,commands)=>active&&commands.some(c=>c.startsWith('stroke=')))
    await page.mouse.down()
    await down
    await frame(active=>active&&++held>=130)
    const closed=frame(active=>!active||++remaining>100)
    await page.mouse.up()
    await closed
    assert(remaining>50&&remaining<90,'Reading time left after release: '+remaining+' frames')
    assert.deepEqual(errors,[])
    console.log('Stationary hold across deadline OK. Resumed for',remaining,'frames')
  }finally{await browser.close()}
})()
