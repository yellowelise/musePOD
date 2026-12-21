// Validate both install options and a damaged part. Never open a serial port.
const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
 const b=await chromium.launch({channel:'chrome'})
 try{
  const p=await b.newPage()
  p.setDefaultTimeout(9000)
  const url='http://127.0.0.1:8765/install/'
  await p.goto(url)
  await p.waitForFunction(()=>document.querySelector('#board').options.length>=2)
  const options=await p.locator('#board option').evaluateAll(nodes=>nodes.map(el=>el.value))
  assert(options.length>=2)
  for(const id of options){
    await p.selectOption('#board',id)
    await p.waitForFunction(id=>document.querySelector('#install').getAttribute('manifest')==='firmware/'+id+'/manifest.json',id)
  }
  await p.route('**/*muse-gadget.bin',r=>r.fulfill({body:Buffer.alloc(128)}))
  await p.reload()
  await p.waitForSelector('#install-status:not(:empty)')
  assert.equal(await p.getAttribute('#install','manifest'),null)
  console.log('Installer checked',options.length,'builds and refused corrupted firmware')
 }finally{await b.close()}
})()
