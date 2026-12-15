// Exercise the rendered POD, without logging or saving the user's chat.
const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const page=await browser.newPage({viewport:{width:1280,height:840}})
    const errors=[]
    page.on('pageerror',err=>errors.push(err.name))
    const display=page.locator('#screen')
    async function gesture(x,y,end=x){
      const box=await display.boundingBox()
      const scale=box.width/466
      await page.mouse.move(box.x+x*scale,box.y+y*scale)
      await page.mouse.down()
      if(end!==x)await page.mouse.move(box.x+end*scale,box.y+y*scale,{steps:16})
      await page.mouse.up()
    }
    const waitFor=async(chat,position)=>{
      await page.waitForFunction(([name,n])=>{
        const [which,count,at]=(document.querySelector('#screen').dataset.reader||'').split(' ')
        return name ? which===name && +count>=n && +at===n : !which
      },[chat,position],{timeout:18000})
    }
    await page.goto('http://127.0.0.1:8765/#muse')
    await page.locator('#openHistory').waitFor({timeout:10000})
    await page.waitForTimeout(600)
    await gesture(54,232,410)
    await waitFor('pod',1)
    assert(!await page.locator('#historyDialog').isVisible())
    await gesture(144,384)
    await waitFor('pod',2)
    await gesture(322,384)
    await waitFor('pod',1)
    await gesture(277,44)
    await waitFor('main',1)
    await gesture(171,44)
    await waitFor('pod',1)
    await gesture(54,230,410)
    await waitFor(null)
    await page.waitForTimeout(500)
    await gesture(410,230,54)
    await waitFor('pod',1)
    // Let the horizontal tile snap finish before the next drag on a busy host.
    await page.waitForTimeout(800)
    await gesture(410,230,54)
    await waitFor(null)
    assert.deepEqual(errors,[])
    console.log('Dial: POD, Prima, Dopo, Principale, Status and back OK')
  }finally{await browser.close()}
})()
