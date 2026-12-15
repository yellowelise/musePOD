const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
;(async()=>{
 const b=await chromium.launch({channel:'chrome'})
 try{
  const p=await b.newPage({viewport:{width:390,height:844}})
  const errors=[]
  p.on('pageerror',err=>errors.push(err.name))
  await p.route('https://test.invalid/**',r=>{
    const f=new URL(r.request().url()).pathname
    if(f==='/api/me')return r.fulfill({status:401,json:{error:'Accesso richiesto.'}})
    if(!f.startsWith('/search/')&&!['/','/pair.js','/app.js','/style.css'].includes(f))return r.abort()
    return r.fulfill({path:path.join('cloud/public',f==='/'?'index.html':f.slice(1))})
  })
  await p.addInitScript(()=>{
    let send
    const enc=new TextEncoder()
    const port={
      readable:new ReadableStream({start(c){send=c}}),
      writable:new WritableStream({write(d){
        const cmd=new TextDecoder().decode(d).trim()
        if(cmd==='>pod.mac')send.enqueue(enc.encode('@pod {"mac":"0212345678AB"}\n'))
        else if(cmd==='>pod.pair='+'a'.repeat(24))send.enqueue(enc.encode('@pod {"ok":true}\n'))
        else throw Error('Unexpected command')
      }}),
      async open(){},async close(){}
    }
    Object.defineProperty(navigator,'serial',{value:{requestPort:async()=>port}})
  })
  await p.goto('https://test.invalid/#usb')
  await p.click('#usbRead')
  await p.waitForSelector('#usbMac:visible')
  assert.equal(await p.locator('#usbMac').innerText(),'02:12:34:56:78:AB')
  await p.fill('#usbCode','a'.repeat(24))
  await p.click('#usbForm button')
  await p.getByText('Associazione completata.',{exact:false}).waitFor({timeout:3000})
  assert.deepEqual(errors,[])
  console.log('Physical pairing UI and USB protocol mock OK')
 }finally{await b.close()}
})()
