// Touch the actual LVGL display. Detect menu pages via the active pagination dot.
const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const p=await browser.newPage({viewport:{width:390,height:844},hasTouch:true,isMobile:true})
    p.setDefaultTimeout(7500)
    const errors=[]
    p.on('pageerror',e=>errors.push(e.message))
    await p.route('**/muse/**',route=>{errors.push('Unexpected request to Muse');return route.abort()})
    await p.goto('http://127.0.0.1:8765/#arcade')
    const screen=p.locator('#screen')
    const page=n=>p.waitForFunction(n=>Number(document.querySelector('#screen').dataset.page)===n,n)
    const group=async n=>{
      await page(1)
      await p.waitForFunction(n=>document.querySelector('#screen').getContext('2d')
        .getImageData(200+22*n,76,1,1).data[1]>220,n)
    }
    await group(0)
    await screen.scrollIntoViewIfNeeded()
    const box=await screen.boundingBox()
    const tap=(x,y)=>p.touchscreen.tap(box.x+x*box.width/466,box.y+y*box.height/466)
    const snap=async name=>{
      if(process.env.POD_PREVIEW){
        await screen.screenshot({path:'.tools/'+name+'-display.png'})
      }
    }
    // Work from outside in. Tapping the outer rings also shifts their neighbor.
    async function solveRings(){
      for(const radius of [115,78,41]){
        const gap=await screen.evaluate((c,r)=>{
          const ctx=c.getContext('2d')
          for(let i=1;i<8;i++){
            const x=233+Math.round(r*Math.sin(Math.PI*i/4))
            const y=241-Math.round(r*Math.cos(Math.PI*i/4))
            const [red,green,blue]=ctx.getImageData(x,y,1,1).data
            if(red+green+blue<395)return i
          }
          return 0
        },radius)
        for(let i=gap;i>0&&i<8;i++){
          await tap(233+radius,241)
          await p.waitForFunction(([radius,i])=>{
            const x=233+Math.round(radius*Math.sin(Math.PI*i/4))
            const y=241-Math.round(radius*Math.cos(Math.PI*i/4))
            const [red,green,blue]=document.querySelector('#screen').getContext('2d').getImageData(x,y,1,1).data
            return red+green+blue>395
          },[radius,i])
        }
      }
      // Completed boards are locked.
      const solved=await pixels()
      await tap(233,200)
      await p.waitForTimeout(300)
      assert(solved===await pixels(),'Rings did not finish')
    }
    const pixels=()=>screen.evaluate(c=>c.toDataURL())
    const names=['orbita','scudo','rimbalzo','corsie','spilli','anelli','nodi','memoria','solitario','sonar']
    const boards=new Set()
    await tap(427,233)
    await group(1)
    for(let n=1;n<=2;n++){
      await tap(427,233)
      await group(n+1)
      await snap('menu-'+n)
      for(let i=0;i<5;i++){
        const j=(n-1)*5+i
        await tap(i===4?233:i%2?315:151,128+91*Math.floor(i/2))
        await page(13+j)
        await snap(names[j])
        const initial=await pixels()
        boards.add(initial)
        if(j===8){
          // Choose a marble instead of an empty socket.
          const point=await screen.evaluate(c=>{
            const ctx=c.getContext('2d')
            for(let k=0;k<10;k++){
              const x=233+Math.round(104*Math.sin(k*Math.PI/5)),y=241-Math.round(104*Math.cos(k*Math.PI/5))
              if(ctx.getImageData(x,y,1,1).data[1]>150)return [x,y]
            }
          })
          assert(point)
          await tap(...point)
        }else if(j===1||j===2)await tap(435,241)
        else if(j===5||j===6||j===7)await tap(233,137)
        else await tap(233,241)
        await p.waitForTimeout(330)
        assert((await pixels())!==initial,names[j]+' did not react')
        if(j===1||j===2){
          await p.waitForFunction(j=>{
            const ctx=document.querySelector('#screen').getContext('2d')
            return ctx.getImageData(j===1?290:353,241,1,1).data[1]>210
          },j)
        }
        if(j===5)await solveRings()
        await tap(297,408)
        await p.waitForTimeout(260)
        await page(j+13)
        await tap(169,408)
        await group(n+1)
      }
    }
    assert.equal(boards.size,10)
    await tap(427,233)
    await group(0)
    await tap(39,233)
    await group(3)
    assert.equal(await screen.getAttribute('data-volume'),'60')
    assert.deepEqual(errors,[])
    console.log('10 circular games, touchscreen, rim control, offline routing, reset and menu paging OK')
  }finally{await browser.close()}
})()
