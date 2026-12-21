const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
 const b=await chromium.launch({channel:'chrome'})
 try{
  const p=await b.newPage()
  p.setDefaultTimeout(7500)
  let model='muse',calls=0,approval=false,otp={otp:{code:'234567',seconds:50}}
  const pictureChoice=Promise.withResolvers()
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
    if(action==='status')json={state:'offline',note:'offline',approval}
    else if(action==='cloud/info'&&model==='example/picture')json={error:'Aggiornamento non disponibile'}
    else if(action==='cloud/info')json={mac:'020000000009',models:[{name:'Mock',category:'Test',id:'example/mock'},{name:'Picture',category:'Immagini',id:'example/picture',kind:'image'}],model,source:'system'}
    else if(action==='cloud/choose'){
      const selected=r.request().postDataJSON().model
      if(selected==='example/picture')await pictureChoice.promise
      model=selected
      json={model}
    }
    else if(action==='cloud/otp')json=otp
    else if(action==='cloud/chat'){
      assert.equal(r.request().postDataJSON().model,model)
      json=model==='example/picture'?{imageId:'1',reply:'Salvata'}:{reply:'Risposta del modello'};calls++
    }else if(action==='cloud/image'){
      assert.equal(r.request().postDataJSON().id,'1')
      json={mime:'image/png',data:require('node:fs').readFileSync(require('node:path').join(__dirname,'brands/muse.png')).toString('base64')}
    }else if(action==='cloud/history'){
      assert.deepEqual(r.request().postDataJSON(),{all:true})
      json={messages:[{role:'assistant',model:'other/demo',text:'Storico del modello',seq:1,at:400}]}
    }else if(action==='history'){
      json={messages:[{role:'assistant',text:'Storico Muse',seq:1,at:300}]}
    }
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
  otp={otp:{code:'345678',seconds:1}}
  await p.click('#showCode')
  await p.getByText('345678').waitFor()
  await p.locator('#podCode').waitFor({state:'hidden',timeout:3000})
  assert.equal(await p.textContent('#digits'),'')
  otp={otp:{code:'456789',seconds:50}}
  await p.click('#showCode')
  await p.getByText('456789').waitFor()
  otp={error:'Offline'}
  await p.locator('#expiry').filter({hasText:'Offline'}).waitFor()
  assert.equal(await p.textContent('#digits'),'')
  await p.click('#hideCode')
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
  assert.deepEqual(await p.locator('#historyRows strong').allTextContents(),['Muse','other/demo'])
  await p.fill('#historySearch','other/')
  assert.equal(await p.locator('#historyRows article').count(),1)
  await p.click('#closeHistory')
  await p.fill('#message','Logo')
  await p.selectOption('#provider','example/picture')
  assert(await p.isDisabled('#message'))
  assert(await p.isDisabled('#chat button'))
  await p.evaluate(()=>document.querySelector('#chat').requestSubmit())
  assert.equal(await p.inputValue('#message'),'Logo')
  pictureChoice.resolve()
  await p.waitForSelector('#message:enabled')
  await p.evaluate(()=>window.refreshModels())
  assert.equal(await p.inputValue('#provider'),'example/picture')
  assert.equal(await p.inputValue('#message'),'Logo')
  assert.equal(calls,1)
  await p.press('#message','Enter')
  await p.waitForSelector('#podImage:visible')
  assert.equal(calls,2)
  await p.click('#podImage')
  assert(!await p.isVisible('#podImage'))
  await p.click('#log .generated')
  assert(await p.isVisible('#podImage'))
  await p.selectOption('#provider','muse')
  await p.locator('#setup').waitFor()
  await p.waitForFunction(()=>document.querySelector('#provider + .select2').textContent.includes('Muse'))
  assert(!await p.isVisible('#podImage'))
  approval=true
  await p.waitForSelector('#museApproval:visible')
  approval=false
  await p.waitForSelector('#museApproval',{state:'hidden'})
  assert.equal(calls,2)
  assert.deepEqual(errors,[])
  console.log('2FA overlay, provider selection, history and chat OK')
 }finally{await b.close()}
})()
