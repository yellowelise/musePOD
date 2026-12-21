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
  let used,server,base,body,invalid=false,hold
  const png=readFileSync(new URL('../scripts/brands/muse.png',import.meta.url)).toString('base64')
  async function start(){
    server=createApp(cfg,db,async(url,o)=>{
      const image=url.endsWith('/images/models')
      if(url.endsWith('/models'))return Response.json({data:[{id:image?'sample/picture':'sample/mock',name:'Sample',architecture:{input_modalities:['text'],output_modalities:[image?'image':'text']},pricing:{prompt:'0',completion:'0'},supported_parameters:['reasoning','structured_outputs'],reasoning:{mandatory:true,supported_efforts:['none','low']}}]})
      used=o.headers.Authorization
      body=JSON.parse(o.body)
      if(hold)await hold()
      if(url.endsWith('/images'))return Response.json({data:[{b64_json:invalid?'YWJj':png}]})
      if(body.model==='sample/mock')return Response.json({choices:[{message:{content:body.response_format?(invalid?'{"risposta":"Milano"}':'{"risposta":"Roma"}'):'Roma'}}]})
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
  assert(info.admin);assert.equal(info.model,'muse');assert.equal(info.models.length,6)
  assert.equal(info.models[5].kind,'image')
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
  // The simulator can change the active model while another tab still shows the old one.
  const second=info.models[1].id
  const edit={id:'sample/mock',previous:model,category:'Conversazione',enabled:true,effort:'low'}
  await post('choose',{mac:other,model:second},t2)
  await post('chat',{...msg,model:second},t2)
  await post('history',{mac:other,model},t2,409)
  await post('clear',{model},user,409)
  await post('clear',{},user,409)
  assert.equal((await post('history',{model:second},user)).messages.length,2)
  const mixed=await post('history',{all:true,mac:other},t2)
  assert.deepEqual(mixed.messages.map(m=>m.model),[model,model,model,model,model,model,second,second])
  assert.equal((await post('history',{all:true},admin)).messages.length,0)
  await post('choose',{model},user)
  // Hold the upstream response while a second client tries to switch providers.
  const entered=Promise.withResolvers(),release=Promise.withResolvers()
  hold=()=>{entered.resolve();return release.promise}
  const pending=post('chat',msg,t2)
  try{
    await Promise.race([entered.promise,pending.then(()=>assert.fail('Expected a pending chat'))])
    await post('choose',{model:second},user,409)
    await post('model',{id:model,enabled:false},admin,409)
    await post('model',edit,admin,409)
    await post('clear',{model},user,409)
  }finally{
    hold=null
    release.resolve()
    await pending
  }
  assert.equal((await post('history',{model},user)).messages.length,8)
  await post('test',edit,user,403)
  await post('test',{...edit,mac},token,403)
  await post('model',{...edit,effort:'none'},admin,400)
  await post('test',{...edit,effort:'high'},admin,400)
  const testResult=await post('test',edit,admin)
  assert.deepEqual(testResult.rows.map(r=>r.ok),[true,true])
  assert.equal(body.response_format.type,'json_schema')
  assert.deepEqual(body.reasoning,{effort:'low',exclude:true})
  invalid=true
  const wrong=(await post('test',edit,admin)).rows[1]
  assert(wrong.valid&&!wrong.ok)
  assert.equal((await post('me',{},user)).model,model)
  await post('model',edit,admin)
  assert.equal((await post('me',{},user)).model,edit.id)
  assert.equal((await post('history',{},user)).messages.length,0)
  await post('chat',{...msg,model:edit.id},t2)
  assert.deepEqual(body.reasoning,{effort:'low',exclude:true})
  assert(!body.response_format)
  await post('model',{id:'sample/mock',category:'Demo',enabled:true},admin)
  assert.equal((await post('me',{},user)).models.filter(m=>m.router===edit.id).length,2)
  await post('model',{id:edit.id,enabled:false},admin)
  assert.equal((await post('me',{},user)).model,'muse')
  const pic={id:'sample/picture',previous:info.models[5].id,kind:'image',category:'Immagini',enabled:true}
  await post('model',pic,admin)
  await post('choose',{mac:other,model:pic.id},t2)
  const generate={...msg,model:pic.id,text:'private drawing'}
  await post('chat',generate,t2,502)
  assert.equal((await post('images',{},user)).images.length,0)
  invalid=false
  assert((await post('test',pic,admin)).rows[0].ok)
  assert.equal((await post('images',{},admin)).images.length,0)
  const {imageId:id}=await post('chat',generate,t2)
  assert.equal(body.response_format,'b64_json')
  assert.equal(body.prompt,generate.text)
  assert.equal((await post('images',{},user)).images[0].prompt,generate.text)
  assert.equal((await post('image',{id,mac:other},t2)).data,png)
  await post('image',{id,mac:other},admin,404)
  await post('removeimage',{id},admin,404)
  await post('removeimage',{id,mac:other},t2,403)
  await post('clear',{model:pic.id},user)
  assert.deepEqual((await post('history',{model:pic.id},user)).messages,[])
  assert.equal((await post('image',{id},user)).mime,'image/png')
  await post('manage',{action:'active',mac:other,value:false},admin)
  await post('me',{},user,401)
  await post('device',{mac:other},t2,401)
  await stop()
  const file=readFileSync(db)
  assert(!file.includes('private message example')&&!file.includes('sk-or-')&&!file.includes(token)&&!file.includes('private drawing')&&!file.includes(png))
  await start()
  assert.equal((await post('device',{mac},token)).source,'system')
  await post('me',{},admin,401)
  const restored=await login(mac,pwd,token)
  assert.equal((await post('admin',{},restored)).models.filter(m=>m.kind==='image').length,1)
  await post('manage',{action:'active',mac:other,value:true},restored)
  const owner=await login(other,created.initial,t2)
  assert.equal((await post('image',{id},owner)).data,png)
  await post('removeimage',{id},owner)
  await post('image',{id},owner,404)
})
