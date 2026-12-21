// Run against scripts/test-profile.py with a disposable, offline app library.
const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const p=await browser.newPage()
    p.setDefaultTimeout(7500)
    const port=Number(process.env.MUSEPOD_PORT||8765)
    const host='http://localhost:'+port
    const ip='http://127.0.0.1:'+port
    const errors=[]
    p.on('pageerror',err=>errors.push(err.message))
    p.on('response',r=>{if(r.url().endsWith('/frame')&&!r.ok())errors.push(r.status())})
    const screen=p.locator('#screen')
    async function wait(n){
      await p.waitForFunction(n=>Number(document.getElementById('screen').dataset.page)===n,n)
      for(let i=0;i<3;i++)await p.waitForResponse(r=>r.url().endsWith('/frame'))
    }
    async function tap(x,y,n){
      const r=await screen.boundingBox()
      await p.mouse.click(r.x+x*r.width/466,r.y+y*r.height/466)
      await wait(n)
    }
    async function cover(){
      return screen.evaluate(c=>{
        const data=c.getContext('2d').getImageData(57,136,150,52).data
        let hash=0
        const colors=new Set()
        for(let i=0;i<data.length;i+=4){
          const rgb=(data[i]<<16)|(data[i+1]<<8)|data[i+2]
          colors.add(rgb)
          hash=(hash*31+rgb)|0
        }
        return {hash,colors:colors.size}
      })
    }
    const blocked=await p.request.post(host+'/frame',{headers:{Origin:ip},data:[]})
    assert.equal(blocked.status(),403)
    await p.goto(host+'/#apps')
    await wait(7)
    await tap(233,181,1)
    assert((await cover()).colors<4,'Run with an empty test library')
    await tap(233,277,1)
    await p.waitForFunction(()=>document.querySelector('#screen').getContext('2d').getImageData(72,152,1,1).data[2]>50)
    const tris=await cover()
    assert(tris.colors>10)
    await tap(112,162,2)
    await tap(233,299,2)
    await tap(146,299,6)
    await tap(233,222,6)
    await tap(166,410,1)
    await p.goto(ip+'/#apps')
    await wait(7)
    await tap(233,181,1)
    assert.deepEqual(await cover(),tris)
    await tap(113,161,2)
    await tap(320,299,3)
    await tap(233,300,1)
    assert((await cover()).colors<4)
    await tap(233,411,7)
    await tap(233,296,1)
    await tap(233,100,1)
    const timer=await cover()
    assert(timer.colors>10 && timer.hash!==tris.hash)
    await tap(120,162,2)
    await tap(233,299,2)
    await p.reload()
    await wait(7)
    await tap(233,181,1)
    assert.deepEqual(await cover(),timer)
    await tap(111,162,2)
    await tap(146,299,6)
    await tap(145,292,6)
    await tap(233,412,1)
    await tap(111,162,2)
    await tap(320,299,3)
    await tap(233,300,1)
    assert.deepEqual(errors,[])
    console.log('Both origins, covers, Tris, Timer, persistent library and removal OK')
  }finally{await browser.close()}
})()
