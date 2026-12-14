const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
 const b=await chromium.launch({channel:'chrome'})
 try{
  const p=await b.newPage()
  const errors=[]
  p.on('pageerror',e=>errors.push(String(e)))
  await p.route('**/muse/**',route=>route.fulfill({json:{state:'offline',note:'Test'}}))
  await p.route('**/frame',route=>route.fulfill({body:Buffer.alloc(466*466*4)}))
  await p.addInitScript(()=>{
    let send
    const enc=new TextEncoder()
    const emit=s=>send.enqueue(enc.encode(s+'\n'))
    const port=new EventTarget()
    window.sent=[]
    const readable=new ReadableStream({start(c){send=c}})
    const writable=new WritableStream({write(bytes){
      const line=new TextDecoder().decode(bytes)
      window.sent.push(line)
      if(line.includes('>status'))emit('@status {"board":"M5Stack TriviaPOD","chat":true}')
      else{
        emit('@chat {"type":"ack","bytes":'+(line.startsWith('>chat+=')?480:485)+'}')
        if(line.startsWith('>chat=')){
          emit('@chat {"type":"sent"}')
          emit('@chat {"type":"text","msg":0,"text":"primo"}')
          emit('@chat {"type":"final","msg":0,"text":"Ciao Andrea"}')
          emit('@chat {"type":"done","complete":true}')
        }
      }
    }})
    Object.assign(port,{readable,writable,async open(){},async close(){}})
    Object.defineProperty(navigator,'serial',{value:{requestPort:async()=>port}})
  })
  await p.goto('http://127.0.0.1:8765/#muse')
  await p.click('#plug',{timeout:5000})
  await p.fill('#message','a'.repeat(480)+'ciao!')
  await p.press('#message','Enter')
  await p.getByText('Ciao Andrea').waitFor({timeout:4000})
  assert.equal(await p.locator('#talk').isDisabled(),true)
  assert.equal((await p.evaluate(()=>sent)).length,3)
  await p.click('#plug')
  await p.locator('#setup').waitFor({timeout:3000})
  assert.deepEqual(errors,[])
  console.log('USB mock OK')
 }finally{await b.close()}
})()
