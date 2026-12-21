// Reproduce the documentation with the real local UI and demo messages only.
const {chromium}=require('../.tools/node_modules/playwright-core')
const fs=require('node:fs/promises')
const assert=require('node:assert/strict')
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const root='http://127.0.0.1:8765'
    const page=await browser.newPage({viewport:{width:1380,height:970},deviceScaleFactor:1.5})
    await fs.mkdir('docs/images',{recursive:true})
    await page.route('**/muse/**',route=>route.abort())
    await page.route('**/frame',route=>route.request().headers()['x-muse-chat']==='demo'
      ?route.continue():route.abort())
    await page.goto(root+'/#demo')
    await page.evaluate(()=>document.fonts.ready)
    await page.waitForTimeout(1400)
    assert(await page.locator('#live').isHidden())
    const screen=page.locator('#screen')
    const b=await screen.boundingBox()
    const cx=b.x+b.width/2,cy=b.y+b.height/2
    async function shot(name){
      await page.mouse.move(10,10)
      await page.screenshot({path:'docs/images/'+name+'.png',
        clip:{x:Math.floor(cx-308),y:Math.floor(cy-308),width:616,height:616}})
    }
    async function swipe(right){
      const direction=right?1:-1
      await page.mouse.move(cx-direction*b.width*.38,cy)
      await page.mouse.down()
      await page.mouse.move(cx+direction*b.width*.38,cy,{steps:16})
      await page.mouse.up()
      await page.waitForTimeout(1050)
    }
    await page.screenshot({path:'docs/images/overview.png'})
    await shot('home')
    await page.fill('#reply','Dal lago segui il sentiero a destra, poi attraversa il ponte e prosegui nel bosco. Dopo circa venti minuti trovi il rifugio e una fontana di acqua fresca.')
    await page.keyboard.press('Tab')
    await page.keyboard.down('Space')
    await page.waitForTimeout(580)
    await shot('listen')
    await page.keyboard.up('Space')
    await page.waitForTimeout(1750)
    await shot('reply')
    await page.waitForTimeout(4250)
    await page.fill('#reply','Il sentiero parte dal lago. Dopo il ponte, segui i cartelli per il rifugio.')
    await page.keyboard.press('Tab')
    await page.keyboard.press('Space')
    await page.waitForTimeout(6000)
    await swipe(true)
    await page.waitForFunction(()=>document.querySelector('#screen').dataset.reader==='pod 2 1',
                               null,{timeout:6000})
    await shot('history')
    await swipe(true)
    await shot('status')
    await swipe(false)
    await swipe(false)
    await swipe(false)
    await shot('apps')
    await swipe(false)
    await shot('settings')
    await page.click('[data-mode=offline]')
    await page.waitForTimeout(900)
    await shot('offline')
  }finally{await browser.close()}
})()
