const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
 const b=await chromium.launch({channel:'chrome',args:['--use-fake-device-for-media-stream','--use-fake-ui-for-media-stream']})
 try {
  const p=await b.newPage()
  const errors=[]
  p.on('pageerror',e=>errors.push(String(e)))
  const url='http://127.0.0.1:8765'
  await p.route('**/frame',r=>r.fulfill({body:Buffer.alloc(466*466*4)}))
  await p.route('**/muse/*',r=>r.fulfill({json:{state:'offline',note:r.request().url().endsWith('/pair')?'Token non valido':'Test'}}))
  await p.goto(url)
  await p.click('#demo')
  await p.click('#openPair')
  assert.equal(p.url(),url+'/#muse')
  if(await p.locator('#setup').isVisible()){
   await p.fill('#token','invalid')
   await p.click('#pair')
   await p.waitForFunction(()=>document.querySelector('#connection').textContent.includes('valido'))
  }
  let state={state:'pairing',phase:'broadcast',bluez:false,note:'Windows',seconds:170}
  await p.route('**/muse/*',r=>r.fulfill({json:state}))
  await p.reload()
  await p.getByText('BLE WINDOWS · 170 s').waitFor({timeout:5000})
  assert(await p.locator('#androidHelp').isVisible())
  state={state:'offline',bluez:true,note:'BlueZ pronto'}
  await p.locator('#adapter', {hasText:'BlueZ pronto.'}).waitFor({timeout:5000})
  assert(await p.locator('#androidHelp').isHidden())
  state={state:'pairing',phase:'broadcast',bluez:true,note:'MuseGadgetAABBCC',seconds:160}
  await p.getByText('BLE BLUEZ · 160 s').waitFor({timeout:5000})
  assert(await p.locator('#androidHelp').isHidden())
  let wav,text
  await p.route('**/muse/*',r=>{
   const action=r.request().url().split('/').pop()
   if(action==='chat')text=r.request().postData()
   if(action==='voice')wav=r.request().postDataBuffer()
   return r.fulfill({json:action==='status'?{state:'online',note:'Test'}:{reply:'Risposta '+action}})
  })
  await p.click('#demo')
  await p.click('#demo')
  await p.click('#openPair')
  assert.equal(p.url(),url+'/#muse')
  await p.fill('#message','Come va?')
  await p.press('#message','Enter')
  await p.getByText('Risposta chat').waitFor({timeout:4000})
  assert.equal(text,'Come va?')
  await p.locator('#talk').hover()
  await p.mouse.down()
  await p.waitForFunction(()=>document.querySelector('#state').textContent==='REGISTRAZIONE',null,{timeout:5000})
  await p.waitForTimeout(1450)
  await p.mouse.up()
  await p.waitForTimeout(300)
  console.log(errors,await p.locator('#log').innerText())
  await p.getByText('Risposta voice').waitFor({timeout:4000})
  assert.equal(wav.toString('ascii',0,4),'RIFF')
  assert.equal(wav.readUInt32LE(24),16000)
  assert.equal(wav.readUInt32LE(40),wav.length-44)
  assert.deepEqual(errors,[])
  console.log('Mock chat + WAV OK',wav.length)
 } finally {await b.close()}
})()
