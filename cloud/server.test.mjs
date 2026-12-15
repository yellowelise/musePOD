import {test} from 'node:test'
import assert from 'node:assert/strict'
import {createHash,randomBytes} from 'node:crypto'
import {createApp,password} from './server.mjs'
import {mkdtempSync,readFileSync,rmSync} from 'node:fs'
import {tmpdir} from 'node:os'
import {join} from 'node:path'
test('POD authentication, authorization, catalog, key precedence, separation and restart',async t=>{
  const dir=mkdtempSync(join(tmpdir(),'pod-test-')),db=join(dir,'test.sqlite')
  const pwd='sample-password-0000',mac='020102030405',other='020102030406'
  const token=randomBytes(32).toString('base64url')
  const cfg={origin:'https://test.invalid',master:randomBytes(32).toString('base64url'),mac,password:await password(pwd),tokenHash:createHash('sha256').update(token).digest('hex')}
  const mockKey=name=>'sk-or-'+name.repeat(26)
  let used,server,base
  async function start(){
    server=createApp(cfg,db,async(url,o)=>{
      if(url.endsWith('/models'))return Response.json({data:[{id:'sample/mock',name:'Sample',architecture:{input_modalities:['text'],output_modalities:['text']},pricing:{prompt:'0',completion:'0'}}]})
      used=o.headers.Authorization
      return Response.json({choices:[{message:{content:'private message example'}}]})
    })
    await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve))
    base='http://127.0.0.1:'+server.address().port
  }
  const stop=()=>new Promise(resolve=>server.close(resolve))
  await start()
  t.after(async()=>{await stop();rmSync(dir,{recursive:true})})
  async function post(path,data={},auth='',expected=200){
    const headers={'Content-Type':'application/json','X-Pod':'1',Origin:cfg.origin}
    if(auth.startsWith('__Host-'))headers.Cookie=auth
    else if(auth)headers.Authorization='Bearer '+auth
    const response=await fetch(base+'/api/'+path,{method:'POST',headers,body:JSON.stringify(data)})
    const result=await response.json()
    assert.equal(response.status,expected,path+' '+result.error)
    return {...result,cookie:response.headers.get('set-cookie')?.split(';')[0]}
  }
  async function login(mac,password,token){
    const {challenge}=await post('login',{mac,password})
    await post('device',{mac},'',401)
    const {otp}=await post('device',{mac},token)
    await post('verify',{mac,challenge,code:'oops'},'',401)
    const {cookie}=await post('verify',{mac,challenge,code:otp.code})
    await post('verify',{mac,challenge,code:otp.code},'',401)
    return cookie
  }
  const admin=await login(mac,pwd,token)
  const info=await post('me',{},admin)
  assert(info.admin);assert.equal(info.model,'muse');assert.equal(info.models.length,5)
  const model=info.models[0].id
  const created=await post('add',{mac:other,kind:'physical',label:'Test'},admin)
  const pair={mac:other,code:created.code}
  const {token:t2}=await post('claim',pair)
  await post('claim',pair,'',403)
  await post('device',{mac:other},token,401)
  await post('admin',{mac},token,403)
  await post('key',{mac,scope:'user',key:''},token,403)
  const user=await login(other,created.initial,t2)
  await post('admin',{},user,403)
  await post('key',{scope:'system',key:mockKey('x')},user,403)
  await post('key',{scope:'system',key:mockKey('s')},admin)
  await post('choose',{mac:other,model:'fake'},t2,403)
  await post('choose',{mac:other,model},t2)
  const msg={mac:other,model,text:'My test'}
  await post('chat',msg,t2,409)
  await post('manage',{mac:other,action:'shared',value:true},admin)
  for(const [scope,id] of [['system','s'],['user','u'],['pod','p']]){
    if(scope!=='system')await post('key',{scope,key:mockKey(id)},user)
    await post('chat',msg,t2)
    assert.equal(used,'Bearer '+mockKey(id))
  }
  await post('choose',{model},admin)
  assert.equal((await post('history',{mac:other},admin)).messages.length,0)
  assert.equal((await post('history',{},user)).messages.length,6)
  await post('model',{id:'sample/mock',category:'Demo',enabled:true},admin)
  await post('model',{id:model,enabled:false},admin)
  assert.equal((await post('me',{},user)).model,'muse')
  await post('manage',{action:'active',mac:other,value:false},admin)
  await post('me',{},user,401)
  await post('device',{mac:other},t2,401)
  await stop()
  const file=readFileSync(db)
  assert(!file.includes('private message example')&&!file.includes('sk-or-')&&!file.includes(token))
  await start()
  assert.equal((await post('device',{mac},token)).source,'system')
  await post('me',{},admin,401)
})
