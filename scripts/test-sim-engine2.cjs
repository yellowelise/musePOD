// Run only on an isolated scripts/test-profile.py instance.
const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
const port=Number(process.env.MUSEPOD_PORT||8789)
assert(port!==8765)
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const p=await browser.newPage()
    p.setDefaultTimeout(7500)
    const errors=[]
    const notes=[]
    p.on('pageerror',e=>errors.push(e.message))
    p.on('response',r=>{
      const note=r.headers()['x-pod-models']
      if(note?.startsWith('~note'))notes.push(note)
    })
    const screen=p.locator('#screen')
    async function wait(n){
      await p.waitForFunction(n=>Number(document.getElementById('screen').dataset.page)===n,n)
      for(let i=0;i<4;i++)await p.waitForResponse(r=>r.url().endsWith('/frame'))
    }
    async function tap(x,y,n){
      const rect=await screen.boundingBox()
      await p.mouse.click(rect.x+x*rect.width/466,rect.y+y*rect.height/466)
      await wait(n)
    }
    async function energy(){
      await p.waitForTimeout(600)
      if(process.env.POD_PREVIEW)await screen.screenshot({path:'.tools/apps-save-'+(energy.k=(energy.k||0)+1)+'.png'})
      return screen.evaluate(c=>{
        const d=c.getContext('2d').getImageData(220,219,26,26).data
        let bits=''
        for(let i=0;i<d.length;i+=4)bits+=d[i]>230?'1':'0'
        return bits
      })
    }
    await p.goto('http://localhost:'+port+'/#apps')
    await wait(7)
    await tap(233,296,1)
    await tap(106,100,1)
    async function swipe(){
      const r=await screen.boundingBox()
      const move=y=>p.mouse.move(r.x+r.width/2,r.y+y*r.height/466)
      await move(320)
      await p.mouse.down()
      for(let y=305;y>=140;y-=15){await move(y);await p.waitForTimeout(20)}
      await p.mouse.up()
      await wait(1)
      await p.waitForTimeout(360)
    }
    // Go through all three batches and scroll against the end of the last one.
    for(let i=0;i<14;i++)await swipe()
    const last=await screen.screenshot()
    await tap(120,298,2)
    await tap(233,396,1)
    assert.deepEqual(await screen.screenshot(),last,'return to the same scroll position')
    await tap(120,298,2)
    await tap(233,299,2)
    await tap(146,299,6)
    await tap(233,242,6)
    const zero=await energy()
    await tap(234,198,6)
    const one=await energy()
    assert.notEqual(zero,one)
    await tap(165,410,1)
    await p.reload()
    await wait(7)
    await tap(233,181,1)
    await tap(123,162,2)
    await tap(146,299,6)
    await tap(234,240,6)
    assert.equal(await energy(),one)
    await tap(165,410,1)
    assert.deepEqual(errors,[])
    console.log('Engine 2 catalog, Idle Reactor, save, reopen and local play OK. Notes received',notes.length)
  }finally{await browser.close()}
})()
