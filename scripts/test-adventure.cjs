const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const p=await browser.newPage({viewport:{width:1280,height:840},hasTouch:true})
    p.setDefaultTimeout(7500)
    const errors=[]
    p.on('pageerror',e=>errors.push(e.message))
    await p.route('**/muse/**',route=>{errors.push('Online request in Arcade');return route.abort()})
    await p.goto('http://127.0.0.1:8765/#arcade')
    const screen=p.locator('#screen')
    const page=n=>p.waitForFunction(n=>Number(document.querySelector('#screen').dataset.page)===n,n)
    const tap=async(x,y)=>{
      const r=await screen.boundingBox()
      await p.touchscreen.tap(r.x+x*r.width/466,r.y+y*r.height/466)
    }
    const snap=async name=>{
      if(process.env.POD_PREVIEW)await screen.screenshot({path:'.tools/'+name+'.png'})
    }
    const board=()=>screen.evaluate(c=>c.getContext('2d').getImageData(30,104,406,265).data
      .reduce((v,b)=>(v*31+b)>>>0,0))
    // Sample only the artwork, above the title strip and inside the frame.
    const covers=new Set()
    async function checkCovers(count){
      const tiles=await screen.evaluate((canvas,count)=>{
        const ctx=canvas.getContext('2d')
        return Array.from({length:count},(_,i)=>{
          const cx=count===5&&i===4?233:i%2?315:151
          const data=ctx.getImageData(cx-64,91*Math.floor(i/2)+92,128,42).data
          let changes=0,hash=0
          for(let k=0;k<data.length;k+=4){
            const rgb=(data[k]<<16)|(data[k+1]<<8)|data[k+2]
            hash=(hash*31+rgb)>>>0
            if(k%512 && (data[k]!==data[k-4] || data[k+1]!==data[k-3] || data[k+2]!==data[k-2]))changes++
          }
          return {changes,hash}
        })
      },count)
      for(const tile of tiles){
        assert(tile.changes>100,'Missing cover illustration')
        covers.add(tile.hash)
      }
    }
    // Locate the gold halo from the rendered pixels, without reading game state.
    async function catchFireflies(){
      for(let i=0;i<12;i++){
        const [x,y]=await screen.evaluate(c=>{
          const data=c.getContext('2d').getImageData(0,90,466,180).data
          let sx=0,sy=0,n=0
          for(let index=0;index<data.length;index+=4){
            const r=data[index],g=data[index+1],b=data[index+2]
            if(r>240&&g>=193&&g<=211&&b>=68&&b<=95){
              sx+=index/4%466
              sy+=Math.floor(index/4/466)
              n++
            }
          }
          if(!n)throw Error('Missing firefly')
          return [sx/n,90+sy/n]
        })
        await tap(x,y)
        await p.waitForTimeout(510)
      }
      await snap('arcade-win')
    }
    await page(1)
    await checkCovers(6)
    await snap('arcade')
    const frames=new Set()
    const names=['bosco','laguna','cosmo','lucciole','slalom','totem']
    for(let i=0;i<6;i++){
      await tap(i%2?315:151,128+91*Math.floor(i/2))
      await page(23+i)
      const before=await board()
      frames.add(before)
      await snap('arcade-'+names[i])
      if(i===3)await catchFireflies()
      else await tap(i===4?137:160,242)
      await p.waitForTimeout(380)
      assert.notEqual(await board(),before,names[i]+' frozen')
      await tap(297,408)
      await p.waitForTimeout(260)
      await page(23+i)
      await tap(169,408)
      await page(1)
      if(i===3)await p.waitForFunction(()=>{
        const data=document.querySelector('#screen').getContext('2d').getImageData(363,190,14,14).data
        let hits=0
        for(let i=0;i<data.length;i+=4)if(data[i]>240&&data[i+1]>200&&data[i+2]<100)hits++
        return hits>=15
      })
    }
    assert.equal(frames.size,6)
    for(let i=1;i<=3;i++){
      await tap(427,233)
      await p.waitForFunction(i=>document.querySelector('#screen').getContext('2d').getImageData(200+22*i,76,1,1).data[1]>220,i)
      await checkCovers(i===1?6:5)
      await snap('arcade-'+['','classics','action','puzzles'][i])
    }
    assert.equal(covers.size,22,'Every game should have distinct artwork')
    await tap(427,233)
    await p.waitForFunction(()=>document.querySelector('#screen').getContext('2d').getImageData(200,76,1,1).data[1]>220)
    await tap(151,128)
    await page(23)
    await p.click('#pwr')
    await page(0)
    assert.deepEqual(errors,[])
    console.log('22 distinct covers, six animated worlds, four galleries, touch, restart and standby OK')
  }finally{await browser.close()}
})()
