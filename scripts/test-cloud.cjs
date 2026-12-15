const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
 const b=await chromium.launch({channel:'chrome'})
 try{
  const p=await b.newPage()
  p.setDefaultTimeout(7500)
  let model='muse',calls=0
  const errors=[]
  p.on('pageerror',e=>{errors.push(e.name);console.error(e.message)})
  await p.addInitScript(()=>{
    const interval=window.setInterval
    window.setInterval=(fn,ms,...args)=>{
      if(ms===20000&&fn.name==='loadCloud')window.refreshModels=fn
      return interval(fn,ms,...args)
    }
  })
  await p.route('**/frame',r=>r.fulfill({body:Buffer.alloc(466*466*4)}))
  await p.route('**/muse/**',async r=>{
    const action=r.request().url().split('/muse/')[1]
    let json={}
    if(action==='status')json={state:'offline',note:'offline'}
    else if(action==='cloud/info')json={mac:'020000000009',models:[{name:'Mock',category:'Test',id:'example/mock'},{name:'Picture',category:'Immagini',id:'example/picture',kind:'image'}],model,source:'system'}
    else if(action==='cloud/choose'){model=r.request().postDataJSON().model;json={model}}
    else if(action==='cloud/otp')json={otp:{code:'234567',seconds:50}}
    else if(action==='cloud/chat'){
      assert.equal(r.request().postDataJSON().model,model)
      json=model==='example/picture'?{imageId:'1',reply:'Salvata'}:{reply:'Risposta del modello'};calls++
    }else if(action==='cloud/image'){
      assert.equal(r.request().postDataJSON().id,'1')
      json={mime:'image/png',data:require('node:fs').readFileSync(require('node:path').join(__dirname,'brands/muse.png')).toString('base64')}
    }else if(action==='cloud/history')json={messages:[{role:'assistant',text:'Storico del modello',seq:1}]}
    else errors.push(action)
    await r.fulfill({json})
  })
  await p.goto('http://127.0.0.1:8765/#muse')
  await p.waitForFunction(()=>document.querySelector('#provider').options.length===3)
  assert.equal(await p.locator('#provider').inputValue(),'muse')
  assert.equal(await p.isVisible('#podCode'),false)
  await p.click('#showCode')
  await p.getByText('234567').waitFor()
  await p.click('#hideCode')
  assert.equal(await p.locator('#digits').innerText(),'')
  await p.click('#provider + .select2 .select2-selection')
  await p.keyboard.type('example/mock')
  await p.evaluate(()=>window.refreshModels())
  assert.equal(await p.inputValue('.select2-search__field'),'example/mock')
  await p.keyboard.press('Enter')
  await p.waitForFunction(()=>document.querySelector('#provider').value==='example/mock'&&!document.querySelector('#provider').disabled)
  await p.fill('#message','Esempio')
  await p.press('#message','Enter')
  await p.getByText('Risposta del modello').waitFor()
  assert.equal(calls,1)
  await p.click('#openHistory')
  await p.getByText('Storico del modello').waitFor()
  await p.click('#closeHistory')
  await p.selectOption('#provider','example/picture')
  await p.fill('#message','Logo')
  await p.press('#message','Enter')
  await p.waitForSelector('#podImage:visible')
  await p.click('#podImage')
  assert(!await p.isVisible('#podImage'))
  await p.click('#log .generated')
  assert(await p.isVisible('#podImage'))
  await p.selectOption('#provider','muse')
  await p.locator('#setup').waitFor()
  await p.waitForFunction(()=>document.querySelector('#provider + .select2').textContent.includes('Muse'))
  assert(!await p.isVisible('#podImage'))
  assert.deepEqual(errors,[])
  console.log('2FA overlay, provider selection, history and chat OK')
 }finally{await b.close()}
})()
