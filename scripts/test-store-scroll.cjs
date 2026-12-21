// Serve only generated public files through Playwright, including a failed page.
const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
const fs=require('node:fs')
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const p=await browser.newPage({viewport:{width:1024,height:720}})
    p.setDefaultTimeout(5000)
    const requests=[], errors=[]
    p.on('pageerror',e=>errors.push(e.message))
    let fail=true
    await p.route('**/*',route=>{
      const path=new URL(route.request().url()).pathname
      if(!/^\/(index\.html|v1\/p\d-\d\.json|[a-z0-9-]+\.png)$/.test(path))return route.abort()
      if(path.endsWith('.json'))requests.push(path)
      if(path==='/v1/p0-1.json' && fail){fail=false;return route.fulfill({status:503})}
      return route.fulfill({path:'.tools/shop'+path})
    })
    await p.goto('https://store.test/index.html')
    const count=n=>p.waitForFunction(n=>document.querySelectorAll('article').length===n,n)
    const bottom=()=>p.evaluate(()=>window.scrollTo(0,document.documentElement.scrollHeight))
    await count(10)
    assert.deepEqual(requests,['/v1/p0-0.json'])
    await bottom()
    await p.getByText('Riprova').click()
    await count(20)
    const items=JSON.parse(fs.readFileSync('.tools/shop/v1/catalog.json'))
    for(let i=20;i<items.length;i+=10){
      await bottom()
      await count(Math.min(i+10,items.length))
    }
    await bottom()
    assert.deepEqual(await p.locator('article h2').allTextContents(),items.map(i=>i.name))
    assert.deepEqual(requests.map(s=>s.split('-')[1][0]),[...'0112345'])
    await p.getByText('Novità',{exact:true}).click()
    await count(10)
    await bottom()
    await count(20)
    await p.getByText('Strumenti',{exact:true}).first().click()
    const tools=items.filter(i=>i.category==='Strumenti')
    await count(tools.length)
    assert.deepEqual(await p.locator('article h2').allTextContents(),tools.map(i=>i.name))
    assert.deepEqual(errors,[])
    console.log('Store web OK',requests.join(' '))
  }finally{await browser.close()}
})()
