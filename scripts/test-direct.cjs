// Web Serial fixture. No board, credentials, or remote requests.
const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const p=await browser.newPage({viewport:{width:390,height:844}})
    const errors=[]
    p.setDefaultTimeout(5000)
    p.on('pageerror',err=>errors.push(err.message))
    await p.route('**/*',r=>{
      const req=r.request()
      if(req.method()!=='GET'||!/^http:\/\/localhost:8766\/diretto(\.js|\.css)?$/.test(req.url())){
        errors.push('Unexpected request')
        return r.abort()
      }
      return r.continue()
    })
    await p.addInitScript(()=>{
      let controller,key=false,photos=0
      const port={
        async open(){},async close(){},
        readable:new ReadableStream({start(c){controller=c}}),
        writable:new WritableStream({write(bytes){
          const command=new TextDecoder().decode(bytes).trim()
          const fail=command==='>pod.key=sk-or-'+('n'.repeat(32))
          if(command==='>pod.key=sk-or-'+('x'.repeat(32)))key=true
          else if(command==='>pod.remove')key=false
          else if(command==='>pod.photo'){
            if(++photos===2)controller.enqueue(new TextEncoder().encode('@photo 0 /9gA\n@photo 3 gP/Z\n'))
          }else if(command.startsWith('>pod.lua.')){
            (window.uploads??=[]).push(command)
          }else if(!fail&&!['>pod.direct','>pod.test'].includes(command))throw Error('Unknown command')
          const data={direct:true,lua:1,key,status:fail?401:200,ok:!fail,models:6}
          if(command==='>pod.photo'&&photos===1)Object.assign(data,{ok:false,status:404})
          controller.enqueue(new TextEncoder().encode('@pod '+JSON.stringify(data)+'\n'))
        }})
      }
      Object.defineProperty(navigator,'serial',{value:{requestPort:async()=>port,addEventListener(){}}})
    })
    await p.goto('http://localhost:8766/diretto')
    await p.click('#connect')
    await p.locator('#status').filter({hasText:'6 modelli'}).waitFor()
    await p.click('#photo')
    await p.locator('#status').filter({hasText:'Apri una foto'}).waitFor()
    const [download]=await Promise.all([p.waitForEvent('download'),p.click('#photo')])
    assert.match(download.suggestedFilename(),/FLUX-\d+\.jpg$/)
    assert.deepEqual(require('node:fs').readFileSync(await download.path()),Buffer.from([255,216,0,128,255,217]))
    await p.click('#test')
    await p.locator('#status').filter({hasText:'raggiungibile'}).waitFor()
    for(const letter of ['x','n']){
      await p.fill('#key','sk-or-'+letter.repeat(32))
      await p.click('#save')
      await p.locator('#status').filter({hasText:letter==='x'?'salvata':'rifiutata'}).waitFor()
      assert.equal(await p.inputValue('#key'),'')
      assert(await p.isEnabled('#remove'))
    }
    p.on('dialog',d=>d.accept())
    const [example]=await Promise.all([p.waitForEvent('download'),p.click('#example')])
    const code=require('node:fs').readFileSync(await example.path())
    await p.setInputFiles('#script',{name:'partita.lua',mimeType:'text/plain',buffer:code})
    await p.click('#installLua')
    await p.locator('#luaStatus').filter({hasText:'installata'}).waitFor()
    await p.click('#restoreLua')
    await p.locator('#luaStatus').filter({hasText:'ripristinata'}).waitFor()
    const transfer=await p.evaluate(()=>window.uploads)
    assert.equal(transfer.shift(),'>pod.lua.begin=1,'+code.length+','+require('node:zlib').crc32(code).toString(16))
    assert.equal(transfer.pop(),'>pod.lua.reset=1')
    assert.equal(transfer.pop(),'>pod.lua.save')
    assert.equal(transfer.map(s=>s.split(',')[1]).join(''),code.toString('hex'))
    await p.click('#remove')
    await p.locator('#status').filter({hasText:'rimossa'}).waitFor()
    assert(await p.isDisabled('#remove'))
    assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    await p.click('#connect')
    assert.deepEqual(errors,[])
    console.log('Direct USB page, connect, check, save, reject, remove, no browser upload OK')
  }finally{await browser.close()}
})()
