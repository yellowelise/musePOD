const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
const fs=require('node:fs/promises')
;(async()=>{
 const b=await chromium.launch({channel:'chrome',args:['--use-fake-device-for-media-stream','--use-fake-ui-for-media-stream']})
 try{
  const p=await b.newPage({viewport:{width:390,height:844}})
  p.setDefaultTimeout(8500)
  const model='audio/test',mac='020102030405',errors=[]
  let paid=0,requestId,bytes
  p.on('pageerror',err=>errors.push(err.message))
  await p.route('**/frame',r=>r.fulfill({body:Buffer.alloc(466*466*4)}))
  await p.route('**/muse/**',r=>{
    const action=r.request().url().split('/muse/')[1]
    let json={}
    if(action==='status')json={state:'offline'}
    else if(action==='diagnostics')json={renderer:true,ble:'windows',muse:'offline',note:'do-not-export'}
    else if(action==='cloud/info')json={mac,model,models:[{id:model,name:'Audio',category:'Chat',audio:1}],source:'user'}
    else if(action==='cloud/chat'){
      paid++
      requestId=r.request().postDataJSON().requestId
      return r.abort()
    }else if(action==='cloud/recover'){
      assert.equal(r.request().postDataJSON().requestId,requestId)
      json={status:'done',reply:'Risposta recuperata'}
    }else if(action==='cloud/voice'){
      const req=r.request()
      assert.equal(req.headers()['x-pod-model'],model)
      assert.notEqual(req.headers()['x-pod-request'],requestId)
      bytes=req.postDataBuffer().length
      json={reply:'Audio inviato'}
    }else if(action==='cloud/history'){
      const before=r.request().postDataJSON().before
      json={messages:[{seq:before?2:4,role:'assistant',text:before?'Vecchio':'Nuovo'}],before:before?null:2}
    }else errors.push(action)
    return r.fulfill({json})
  })
  await p.goto('http://127.0.0.1:8765/#muse')
  await p.fill('#message','Esempio')
  await p.press('#message','Enter')
  await p.waitForSelector('#recover:visible')
  await p.fill('#message','Seconda domanda')
  const warning=p.waitForEvent('dialog').then(d=>d.dismiss())
  await p.press('#message','Enter')
  await warning
  assert.equal(await p.inputValue('#message'),'Seconda domanda')
  assert.equal(paid,1)
  await p.reload()
  await p.click('#recover')
  await p.getByText('Risposta recuperata').waitFor()
  assert.equal(paid,1)
  assert(!await p.isVisible('#recover'))
  await p.click('#openHistory')
  await p.click('#older')
  await p.getByText('Vecchio').waitFor()
  assert.equal(await p.locator('#historyRows article').count(),2)
  await p.click('#closeHistory')
  assert(await p.isDisabled('#talk'))
  await p.check('#cloudMic')
  await p.locator('#talk').hover()
  await p.mouse.down()
  await p.waitForFunction(()=>document.querySelector('#state').textContent==='REGISTRAZIONE')
  await p.waitForTimeout(1000)
  await p.mouse.up()
  await p.getByText('Audio inviato').waitFor()
  assert(bytes>=8000&&bytes%2===0)
  await p.click('#health')
  const download=p.waitForEvent('download')
  await p.click('#healthSave')
  const report=await fs.readFile(await (await download).path(),'utf8')
  for(const value of [mac,requestId,'do-not-export','Esempio','Risposta recuperata'])assert(!report.includes(value))
  assert.equal(JSON.parse(report).checks.length,6)
  assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
  assert.deepEqual(errors,[])
  console.log('Offline recovery after reload, pagination, opt-in audio and anonymous diagnostics OK')
 }finally{await b.close()}
})()
