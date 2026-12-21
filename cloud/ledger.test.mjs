import {test} from 'node:test'
import assert from 'node:assert/strict'
import {randomUUID,randomBytes,createHash} from 'node:crypto'
import {mkdtempSync,rmSync,readFileSync} from 'node:fs'
import {tmpdir} from 'node:os'
import {join} from 'node:path'
import {createApp,password} from './server.mjs'

test('Recovery, monthly spending, voice, pagination and retired chats',async t=>{
  const dir=mkdtempSync(join(tmpdir(),'pod-ledger-'))
  const token=randomBytes(32).toString('base64url'),mac='020102030405',pwd='test-credential-0000'
  const cfg={mac,origin:'https://test.invalid',master:randomBytes(32).toString('base64url'),
    password:await password(pwd),tokenHash:createHash('sha256').update(token).digest('hex')}
  const db=join(dir,'test.sqlite')
  const png=readFileSync(new URL('../scripts/brands/muse.png',import.meta.url)).toString('base64')
  let cookie,server,base,upstream=0,body,hold,fail=false
  let time=Date.UTC(2026,1,1)
  t.mock.method(Date,'now',()=>time)
  const stop=()=>new Promise(resolve=>server.close(resolve))
  t.after(async()=>{if(server.listening)await stop();rmSync(dir,{recursive:true})})
  async function start(){
    server=createApp(cfg,db,async(url,o)=>{
      if(url.endsWith('/models'))return Response.json({data:[{id:'sample/new',name:'New',architecture:{input_modalities:['text'],output_modalities:['text']},pricing:{prompt:'0',completion:'0'}}]})
      ++upstream
      body=JSON.parse(o.body)
      if(hold)await hold()
      if(fail)throw Error('Network interrupted')
      return Response.json({usage:{cost:0.0125},choices:[{message:{content:'Risposta '+upstream}}],data:[{b64_json:png}]})
    })
    await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve))
    base='http://127.0.0.1:'+server.address().port
    const {challenge}=await post('login',{mac,password:pwd})
    const {otp}=await post('device',{mac},200,true)
    cookie=(await post('verify',{mac,challenge,code:otp.code})).cookie
  }
  async function post(path,data={},status=200,device=false){
    const headers={'Content-Type':'application/json','X-Pod':'1',Origin:cfg.origin}
    if(device)headers.Authorization='Bearer '+token
    else if(cookie)headers.Cookie=cookie
    let body=JSON.stringify(data)
    if(path==='voice'){
      Object.assign(headers,{'Content-Type':'application/octet-stream','X-Pod-Mac':mac,'X-Pod-Model':data.model,'X-Pod-Request':data.requestId})
      body=Buffer.alloc(16000)
    }
    const r=await fetch(base+'/api/'+path,{method:'POST',headers,body})
    const json=await r.json()
    assert.equal(r.status,status,path+' '+JSON.stringify(json).slice(0,120))
    return {...json,cookie:r.headers.get('set-cookie')?.split(';')[0]}
  }
  await start()
  const {models}=await post('me'),model=models[0].id,picture=models.at(-1).id
  await post('key',{scope:'pod',key:'sk-or-'+'p'.repeat(26)})
  await post('choose',{model:picture})
  await post('budget',{budget:0.01})
  const requestId=randomUUID(),draw={requestId,model:picture,text:'Test'}
  const entered=Promise.withResolvers(),release=Promise.withResolvers()
  hold=()=>{entered.resolve();return release.promise}
  const job=post('chat',draw)
  try{
    await Promise.race([entered.promise,job.then(()=>assert.fail('expected a pending job'))])
    assert.equal((await post('chat',draw)).status,'pending')
    assert.equal((await post('recover',{mac,requestId},200,true)).status,'pending')
  }finally{hold=null;release.resolve()}
  const {imageId,balance}=await job
  assert.equal(balance.spent,0.0125)
  assert(imageId)
  await stop()
  await start()
  assert.equal((await post('recover',{requestId})).imageId,imageId)
  assert.equal((await post('chat',draw)).imageId,imageId)
  await post('chat',{...draw,requestId:randomUUID()},409)
  assert.equal(upstream,1)
  const report=await post('usage')
  assert.equal(report.spent,0.0125)
  assert.equal(report.budget,0.01)
  assert.equal(report.rows[0].source,'pod')
  await post('budget',{budget:0})
  await post('clear',{model:picture})
  assert.equal((await post('recover',{requestId})).imageId,imageId)
  await post('removeimage',{id:imageId})
  assert.equal((await post('recover',{requestId})).status,'removed')
  assert.equal((await post('usage')).jobs[0].status,'removed')
  await post('choose',{model})
  await post('voice',{model,requestId:randomUUID()},200,true)
  const input=body.messages.at(-1).content[1].input_audio
  const wav=Buffer.from(input.data,'base64')
  assert.equal(input.format,'wav')
  assert.equal(wav.readUInt32LE(24),16000)
  assert.equal(wav.length,16044)
  const interrupted={model,requestId:randomUUID(),text:'Timeout'}
  fail=true
  await post('chat',interrupted,502)
  fail=false
  assert.equal((await post('chat',interrupted)).status,'unknown')
  assert.equal(upstream,3)
  for(let i=1;i<=53;i++){
    if(i%8===0)time+=61000
    await post('chat',{model,text:'Domanda '+i,requestId:randomUUID()})
  }
  let before=null,questions=[]
  do{
    const r=await post('history',{mac,model,before},200,true)
    assert.equal(r.messages.length,20)
    questions.unshift(...r.messages.filter(m=>m.role==='user').map(m=>m.text))
    before=r.before
  }while(before)
  assert.deepEqual(questions,Array.from({length:50},(_,i)=>'Domanda '+(i+4)))
  await post('model',{previous:model,id:'sample/new',category:'Test',enabled:true})
  assert.equal((await post('archives')).chats[0].pairs,50)
  assert.equal((await post('archive',{model})).messages.length,20)
  await post('archive',{model,mac},403,true)
  await post('erase',{model,mac},403,true)
  await post('erase',{model})
  assert.equal((await post('archives')).chats.length,0)
  assert.equal((await post('recover',{requestId})).status,'removed')
  await post('voice',{model:'sample/new',requestId:randomUUID()},409,true)
})
