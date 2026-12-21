import http from 'node:http'
import {DatabaseSync} from 'node:sqlite'
import {readFileSync} from 'node:fs'
import {createHash,randomBytes,randomInt,createCipheriv,createDecipheriv,scrypt,timingSafeEqual} from 'node:crypto'
import {promisify} from 'node:util'
import {pathToFileURL} from 'node:url'
import {catalogEntries,imageRequest,probe,raster,textRequest} from './ai.mjs'
import {ledger,audioPrompt} from './ledger.mjs'

const seeds=JSON.parse(readFileSync(new URL('./models.json',import.meta.url)))
const str=(v,max=200)=>typeof v==='string' && v.length<=max ? v.trim() : ''
const random=(n=32)=>randomBytes(n).toString('base64url')
const hash=v=>createHash('sha256').update(v).digest('hex')
const macOf=v=>str(v,17).replace(/[:-]/g,'').toUpperCase()
const validMac=v=>/^[A-F0-9]{12}$/.test(v)&&v!=='000000000000'&&!(parseInt(v.slice(0,2),16)&1)
const keyDerive=promisify(scrypt)
export async function password(text,salt=random(16)){
  const key=await keyDerive(text,salt,32,{N:32768,r:8,p:3,maxmem:64*1024*1024})
  return salt+'.'+key.toString('hex')
}
function check(ok,status=400,message='Richiesta non valida'){
  if(!ok)throw Object.assign(new Error(message),{status})
}
const now=()=>Date.now()
export function createApp(cfg,dbfile='/data/pod.sqlite',remote=fetch){
  const key=Buffer.from(cfg.master,'base64url')
  if(key.length!==32||!validMac(cfg.mac)||!cfg.password||!cfg.tokenHash)throw Error('Configurazione mancante')
  const origin=new URL(cfg.origin).origin
  const files=new Map(['index.html','style.css','app.js','pair.js','search/jquery.slim.min.js','search/select2.min.js',
    'search/select2.min.css','search/picker.js','search/picker.css'].map(name=>
    [name==='index.html'?'/':'/'+name,readFileSync(new URL('./public/'+name,import.meta.url))]))
  const db=new DatabaseSync(dbfile)
  db.exec('PRAGMA journal_mode=WAL; PRAGMA foreign_keys=ON; PRAGMA busy_timeout=5000;')
  db.exec('CREATE TABLE IF NOT EXISTS users(id TEXT PRIMARY KEY, pass TEXT NOT NULL, admin INTEGER DEFAULT 0, private TEXT);'+
    "CREATE TABLE IF NOT EXISTS pods(mac TEXT PRIMARY KEY, uid TEXT REFERENCES users(id), label TEXT, kind TEXT, token TEXT UNIQUE, claim TEXT, expiry INTEGER, active INTEGER DEFAULT 1, shared INTEGER DEFAULT 0, model TEXT DEFAULT 'muse', private TEXT, seen INTEGER, calls INTEGER DEFAULT 0);"+
    'CREATE TABLE IF NOT EXISTS models(id TEXT PRIMARY KEY,name TEXT,category TEXT,prompt TEXT,enabled INTEGER DEFAULT 1);'+
    'CREATE TABLE IF NOT EXISTS settings(id TEXT PRIMARY KEY,value TEXT);'+
    'CREATE TABLE IF NOT EXISTS turns(id INTEGER PRIMARY KEY,mac TEXT REFERENCES pods(mac),model TEXT,question TEXT,answer TEXT,ts INTEGER);'+
    'CREATE INDEX IF NOT EXISTS history ON turns(mac,model,id)')
  const run=(q,...v)=>db.prepare(q).run(...v)
  const one=(q,...v)=>db.prepare(q).get(...v)
  const all=(q,...v)=>db.prepare(q).all(...v)
  function transaction(fn){
    db.exec('BEGIN IMMEDIATE')
    try{const result=fn();db.exec('COMMIT');return result}
    catch(e){db.exec('ROLLBACK');throw e}
  }
  function seal(id,plain){
    const iv=randomBytes(12),c=createCipheriv('aes-256-gcm',key,iv)
    c.setAAD(Buffer.from(id))
    return Buffer.concat([iv,c.update(plain,'utf8'),c.final(),c.getAuthTag()]).toString('base64')
  }
  function open(id,s){
    const b=Buffer.from(s,'base64'),c=createDecipheriv('aes-256-gcm',key,b.subarray(0,12))
    c.setAAD(Buffer.from(id));c.setAuthTag(b.subarray(-16))
    return Buffer.concat([c.update(b.subarray(12,-16)),c.final()]).toString()
  }
  if(!one('SELECT id FROM users LIMIT 1'))transaction(()=>{
    run('INSERT INTO users(id,pass,admin) VALUES(?,?,1)',cfg.mac,cfg.password)
    run('INSERT INTO pods(mac,uid,label,kind,token,shared) VALUES(?,?,?,?,?,1)',cfg.mac,cfg.mac,'POD amministratore','virtual',cfg.tokenHash)
    for(const m of seeds)run('INSERT INTO models(id,name,category,prompt) VALUES(?,?,?,?)',...m)
    run('INSERT INTO settings VALUES(?,?)','check',seal('check','ok'))
  })
  if(open('check',one("SELECT value FROM settings WHERE id='check'").value)!=='ok')throw Error('Chiave non valida')
  if(!all('PRAGMA table_info(models)').some(c=>c.name==='router'))transaction(()=>{
    db.exec("ALTER TABLE models ADD COLUMN router TEXT; ALTER TABLE models ADD COLUMN kind TEXT NOT NULL DEFAULT 'text'; ALTER TABLE models ADD COLUMN effort TEXT NOT NULL DEFAULT 'auto'; UPDATE models SET router=id;")
    const flux='black-forest-labs/flux.2-klein-4b'
    run("INSERT INTO models(id,router,name,category,prompt,kind) VALUES(?,?,'FLUX.2 Klein 4B','Immagini','','image')",flux,flux)
    db.exec('CREATE TABLE images(id TEXT PRIMARY KEY,mac TEXT REFERENCES pods(mac),model TEXT,ts INTEGER,prompt TEXT,mime TEXT,payload TEXT); CREATE INDEX gallery ON images(mac,ts)')
  })
  if(!all('PRAGMA table_info(models)').some(c=>c.name==='audio'))transaction(()=>{
    db.exec("ALTER TABLE models ADD COLUMN audio INTEGER DEFAULT 0; UPDATE models SET audio=1 WHERE router='google/gemini-2.5-flash-lite' AND kind='text'")
  })
  const usage=ledger({db,run,one,all,check,now,open})
  const sessions=new Map(),pending=new Map(),rates=new Map(),busy=new Map()
  function requireIdleModel(id){
    check(![...busy.values()].includes(id),409,'Modello in uso. Attendi la fine della risposta e riprova.')
  }
  const gc=setInterval(()=>{
    for(const map of [sessions,pending,rates])for(const [k,v] of map)if(v.until<=now())map.delete(k)
  },30000).unref()
  function limit(k,n,ms=60000){
    let r=rates.get(k)
    if(!r||r.until<=now()){r={n:0,until:now()+ms};rates.set(k,r)}
    check(++r.n<=n,429,'Troppi tentativi. Riprova tra poco.')
  }
  function revoke(mac){
    pending.delete(mac)
    for(const [k,v] of sessions)if(v.mac===mac)sessions.delete(k)
  }
  const system=()=>one("SELECT value FROM settings WHERE id='system'")?.value
  const device=mac=>one('SELECT p.*,u.admin,u.private AS personal,u.pass FROM pods p JOIN users u ON u.id=p.uid WHERE mac=?',mac)
  const enabled=()=>all('SELECT id,router,name,category,kind,effort,audio FROM models WHERE enabled=1 ORDER BY rowid')
  const keySource=d=>d.private?'pod':d.personal?'user':d.shared&&system()?'system':'none'
  const details=d=>({mac:d.mac,label:d.label,kind:d.kind,model:d.model,active:!!d.active,shared:!!d.shared,
    source:keySource(d),...usage.balance(d.mac),
    audio:!!one('SELECT audio FROM models WHERE enabled=1 AND id=?',d.model)?.audio,
    hasPod:!!d.private,hasUser:!!d.personal,models:enabled()})
  async function router(path,opts={}){
    try{
      const r=await remote('https://openrouter.ai/api/v1/'+path,{...opts,redirect:'error',signal:AbortSignal.timeout(45000)})
      if(!r.ok)throw Object.assign(Error(({400:'Parametri rifiutati da OpenRouter.',401:'Chiave OpenRouter non valida.',402:'Credito insufficiente.',403:'Richiesta rifiutata.',404:'Nessun endpoint compatibile.',429:'Limite OpenRouter raggiunto.'})[r.status]||'Servizio OpenRouter non disponibile.'),{status:502,stop:[401,402,403,429].includes(r.status)})
      const chunks=[]
      let size=0
      for await(const chunk of r.body){
        size+=chunk.length
        check(size<=10*1024*1024,502,'Risposta troppo grande.')
        chunks.push(chunk)
      }
      let data
      try{data=JSON.parse(Buffer.concat(chunks))}catch{check(false,502,'OpenRouter ha inviato JSON non valido.')}
      check(data&&!data.error,502,'Errore nella risposta OpenRouter.')
      return data
    }catch(e){if(e.status===502)throw e;check(false,502,'OpenRouter non raggiungibile.')}
  }
  const catalogues=new Map()
  async function catalog(kind){
    check(['text','image'].includes(kind))
    if(!(catalogues.get(kind)?.until>now())){
      const {data}=await router(kind==='image'?'images/models':'models')
      check(Array.isArray(data),502,'Catalogo non disponibile.')
      catalogues.set(kind,{entries:catalogEntries(data,kind),until:now()+3600000})
    }
    return catalogues.get(kind).entries
  }
  function sender(d,kind){
    const source=keySource(d)
    check(source!=='none',409,'Configura una chiave OpenRouter.')
    const secret=d.private?open('pod'+d.mac,d.private):d.personal?open('user'+d.uid,d.personal):open('system',system())
    return async (body,request)=>{
      usage.authorize(d.mac,source,kind)
      if(request)usage.begin(d.mac,request,d.model)
      const result=await router(kind==='image'?'images':'chat/completions',{method:'POST',headers:{Authorization:'Bearer '+secret,'Content-Type':'application/json'},body:JSON.stringify(body)})
      usage.record(d.mac,body.model,source,result)
      return result
    }
  }
  const fields='mac,uid,label,kind,active,shared,model,seen,calls,token IS NOT NULL AS paired'
  async function api(route,b,req,res){
    const cookie=req.headers.cookie?.match(/(?:^|; )__Host-pod=([a-zA-Z0-9_-]+)/)?.[1]||''
    const session=sessions.get(hash(cookie))
    const mac=macOf(b.mac)
    const sid=v=>res.setHeader('Set-Cookie','__Host-pod='+v+'; Secure; HttpOnly; SameSite=Strict; Path=/; Max-Age='+(v?28800:0))
    if(route==='logout'){sessions.delete(hash(cookie));sid('');return {}}
    if(route==='login'){
      check(validMac(mac)&&str(b.password,256))
      limit('login',80);limit('password'+mac,8,300000)
      const d=device(mac)
      const expected=d?.pass||cfg.password
      const supplied=await password(b.password,expected.split('.')[0])
      check(d?.active&&d.token&&timingSafeEqual(Buffer.from(expected),Buffer.from(supplied)),401,'Credenziali non valide o POD non attivo.')
      const challenge=random()
      pending.set(mac,{challenge,code:String(randomInt(1000000)).padStart(6,'0'),until:now()+90000,tries:0,token:d.token,pass:d.pass})
      return {challenge}
    }
    if(route==='verify'){
      const c=pending.get(mac),d=device(mac)
      check(c&&c.until>now()&&d?.active&&c.challenge===b.challenge&&d.token===c.token&&d.pass===c.pass,401,'Accedi di nuovo.')
      if(++c.tries>=5)pending.delete(mac)
      check(c.code===b.code,401,'Codice errato o scaduto.')
      pending.delete(mac)
      const id=random()
      sessions.set(hash(id),{mac,until:now()+28800000})
      sid(id)
      return {ok:true}
    }
    if(route==='claim'){
      check(validMac(mac));limit('claim',60);limit('claim'+mac,10)
      const token=random()
      check(run('UPDATE pods SET token=?,claim=NULL,expiry=NULL WHERE mac=? AND claim=? AND expiry>? AND active=1',hash(token),mac,hash(str(b.code)),now()).changes,403,'Codice di abbinamento non valido o scaduto.')
      return {mac,token}
    }
    const bearer=req.headers.authorization?.match(/^Bearer ([\w-]{43})$/)?.[1]
    let d
    if(bearer){
      d=device(mac)
      check(d?.active&&d.token===hash(bearer),401,'POD non autorizzato.')
      if(!d.seen||d.seen<now()-60000)run('UPDATE pods SET seen=? WHERE mac=?',now(),mac)
      if(route==='device'){
        const c=pending.get(mac)
        return {...details(d),otp:c&&c.token===d.token&&c.until>now()?{code:c.code,seconds:Math.ceil((c.until-now())/1000)}:null}
      }
      check(['chat','voice','recover','choose','history','image'].includes(route),403)
    }else{
      check(session&&session.until>now(),401,'Accesso richiesto.')
      d=device(session.mac)
      check(d?.active,401)
    }
    const admin=!bearer&&d.admin&&d.uid===d.mac
    if(route==='me')return {...details(d),admin:!!admin,pods:all('SELECT '+fields+' FROM pods WHERE uid=?',d.uid)}
    if(route==='password'){
      check(str(b.password,256).length>=14,400,'Usa almeno 14 caratteri.')
      const pass=await password(b.password)
      check(sessions.has(hash(cookie)),401)
      run('UPDATE users SET pass=? WHERE id=?',pass,d.uid)
      for(const row of all('SELECT mac FROM pods WHERE uid=?',d.uid))revoke(row.mac)
      sid('');return {ok:true}
    }
    if(route==='key'){
      check(['pod','user','system'].includes(b.scope)&&typeof b.key==='string')
      check(b.scope!=='system'||admin,403)
      const secret=b.key.trim()
      check(!secret||/^sk-or-[a-zA-Z0-9_-]{20,220}$/.test(secret),400,'Formato chiave non valido.')
      if(b.scope==='system')run("INSERT OR REPLACE INTO settings VALUES('system',?)",secret?seal('system',secret):null)
      else if(b.scope==='user')run('UPDATE users SET private=? WHERE id=?',secret?seal('user'+d.uid,secret):null,d.uid)
      else run('UPDATE pods SET private=? WHERE mac=?',secret?seal('pod'+d.mac,secret):null,d.mac)
      return {ok:true}
    }
    if(route==='choose'){
      check(b.model==='muse'||enabled().some(m=>m.id===b.model),403,'Modello disabilitato.')
      check(b.model===d.model||!busy.has(d.mac),409,'Risposta in corso. Attendi prima di cambiare modello.')
      run('UPDATE pods SET model=? WHERE mac=?',b.model,d.mac)
      return {model:b.model}
    }
    if(route==='usage')return {...usage.report(d.mac),jobs:usage.recent(d.mac)}
    if(route==='budget')return usage.budget(d.mac,b.budget)
    if(route==='archives'){
      const chats=all('SELECT model,count(*) pairs,max(ts) ts FROM turns WHERE mac=? GROUP BY model ORDER BY ts DESC',d.mac)
      return {chats}
    }
    if(route==='erase'){
      check(str(b.model,224)&&busy.get(d.mac)!==b.model,409)
      run('DELETE FROM turns WHERE mac=? AND model=?',d.mac,b.model)
      return {ok:true}
    }
    let request
    if(['chat','voice','recover'].includes(route)){
      request=b.requestId??req.headers['x-pod-request']??(route==='chat'?random(18):'')
      check(typeof request==='string'&&/^[a-zA-Z0-9_-]{16,80}$/.test(request))
      const prior=usage.lookup(d.mac,request)
      if(route==='recover'){check(prior,404,'Nessuna richiesta registrata.');return {...prior,balance:usage.balance(d.mac)}}
      if(prior){
        check(prior.model===b.model,409,'ID già usato per un altro modello.')
        return {...prior,balance:usage.balance(d.mac)}
      }
    }
    // Older readers omit the model. Destructive requests must always identify it.
    if(route==='voice'||route==='chat'||route==='clear'||(route==='history'&&b.model!==undefined)){
      check(b.model===d.model,409,'Il modello è cambiato. Aggiorna il POD.')
    }
    if(route==='history'||route==='archive'){
      const model=route==='archive'?str(b.model,224):d.model
      const before=b.before??Number.MAX_SAFE_INTEGER
      check(model&&Number.isSafeInteger(before)&&before>0)
      const combined=route==='history'&&b.all===true
      const rows=combined
        ?all('SELECT id,model,question,answer,ts FROM turns WHERE mac=? AND id<? ORDER BY id DESC LIMIT 11',d.mac,before)
        :all('SELECT id,model,question,answer,ts FROM turns WHERE mac=? AND model=? AND id<? ORDER BY id DESC LIMIT 11',d.mac,model,before)
      const cursor=rows.length>10?rows[9].id:null
      return {before:cursor,messages:rows.slice(0,10).reverse().flatMap(r=>['user','assistant'].map((role,i)=>({
        seq:2*r.id+i,role,text:open(d.mac+r.model,i?r.answer:r.question),at:r.ts,...(combined?{model:r.model}:{})
      })))}
    }
    if(route==='clear'){
      check(!busy.has(d.mac),409,'Risposta in corso. Attendi prima di cancellare la cronologia.')
      run('DELETE FROM turns WHERE mac=? AND model=?',d.mac,d.model)
      return {ok:true}
    }
    if(route==='images'){
      const list=all('SELECT id,model,ts,prompt FROM images WHERE mac=? ORDER BY ts DESC',d.mac)
      return {images:list.map(i=>({...i,prompt:open('caption'+d.mac+i.id,i.prompt)}))}
    }
    if(route==='image'){
      const item=one('SELECT mime,payload FROM images WHERE mac=? AND id=?',d.mac,str(b.id))
      check(item,404,'Immagine non trovata.')
      return {mime:item.mime,data:open('image'+d.mac+b.id,item.payload)}
    }
    if(route==='removeimage'){
      check(run('DELETE FROM images WHERE mac=? AND id=?',d.mac,str(b.id)).changes,404)
      return {ok:true}
    }
    if(route==='chat'||route==='voice'){
      const voice=route==='voice'
      check(!voice||d.model!=='muse',409,'Seleziona un modello audio.')
      if(d.model==='muse')return {local:true,model:'muse'}
      const model=one('SELECT * FROM models WHERE id=? AND enabled=1',d.model)
      check(model,403,'Modello non disponibile.')
      check(!voice||model.audio&&model.kind==='text',409,'Il modello non supporta la voce.')
      const input=voice?'Nota vocale':str(b.text,6000)
      check(input);check(!busy.has(d.mac),409,'Risposta in corso.')
      const generate=sender(d,model.kind)
      const imageMode=model.kind==='image'
      if(imageMode)check(one('SELECT count(*) n FROM images WHERE mac=?',d.mac).n<30,409,'Galleria piena. Elimina una delle 30 immagini per continuare.')
      const conversation=d.mac+d.model
      const messages=[{role:'system',content:model.prompt+' Usa la lingua della domanda. Preferisci risposte concise.'}]
      if(!imageMode)for(const r of all('SELECT question,answer FROM turns WHERE mac=? AND model=? ORDER BY id DESC LIMIT 4',d.mac,d.model).reverse()){
        messages.push({role:'user',content:open(conversation,r.question)},{role:'assistant',content:open(conversation,r.answer)})
      }
      messages.push({role:'user',content:voice?audioPrompt(b.pcm):input})
      busy.set(d.mac,d.model)
      try{
        const result=await generate(imageMode?imageRequest(model,input):textRequest(model,messages),request)
        const image=imageMode&&raster(result),imageId=imageMode?random(16):undefined
        check(!imageMode||image,502,'Immagine assente, non valida o superiore a 6 MiB.')
        const reply=imageMode?'Immagine salvata in Galleria nella console POD.':str(result.choices?.[0]?.message?.content,24000)
        check(reply,502,'Risposta vuota. Riprova con un altro modello.')
        const current=device(d.mac)
        check(current.active&&current.model===model.id&&current.token===d.token,409,'Configurazione modificata.')
        transaction(()=>{
          if(image)run('INSERT INTO images VALUES(?,?,?,?,?,?,?)',imageId,d.mac,model.router,now(),seal('caption'+d.mac+imageId,input),image.mime,seal('image'+d.mac+imageId,image.data))
          const turn=run('INSERT INTO turns(mac,model,question,answer,ts) VALUES(?,?,?,?,?)',d.mac,d.model,seal(conversation,input),seal(conversation,reply),now())
          usage.finish(d.mac,request,turn.lastInsertRowid,imageId)
          run('DELETE FROM turns WHERE mac=? AND model=? AND id NOT IN (SELECT id FROM turns WHERE mac=? AND model=? ORDER BY id DESC LIMIT 50)',d.mac,d.model,d.mac,d.model)
          run('UPDATE pods SET calls=calls+1 WHERE mac=?',d.mac)
        })
        return {reply,model:d.model,imageId,requestId:request,status:'done',balance:usage.balance(d.mac)}
      }catch(e){
        usage.fail(d.mac,request)
        throw e
      }finally{busy.delete(d.mac)}
    }
    if(route==='add'){
      check(validMac(mac)&&['physical','virtual'].includes(b.kind)&&str(b.label,48))
      const linked=b.linked===true
      check(admin||linked,403)
      check(!one('SELECT mac FROM pods WHERE mac=?',mac),409,'MAC già registrato.')
      check(!linked||one('SELECT count(*) n FROM pods WHERE uid=?',d.uid).n<10,409)
      const initial=linked?null:random(18),code=random(18)
      const pass=initial?await password(initial):null
      transaction(()=>{
        if(pass)run('INSERT INTO users(id,pass) VALUES(?,?)',mac,pass)
        run('INSERT INTO pods(mac,uid,label,kind,claim,expiry) VALUES(?,?,?,?,?,?)',mac,linked?d.uid:mac,str(b.label,48),b.kind,hash(code),now()+900000)
      })
      return {initial,code}
    }
    check(admin,403,'Richiesto superadmin.')
    if(route==='admin')return {pods:all('SELECT '+fields+' FROM pods ORDER BY rowid'),models:all('SELECT * FROM models ORDER BY rowid'),system:!!system()}
    if(route==='catalog')return {models:await catalog(b.kind??'text')}
    if(route==='model'&&b.enabled===false){
      const id=str(b.id)
      requireIdleModel(id)
      transaction(()=>{
        check(run('UPDATE models SET enabled=0 WHERE id=?',id).changes,404)
        run("UPDATE pods SET model='muse' WHERE model=?",id)
      })
      return {ok:true}
    }
    if(route==='test'||route==='model'){
      check(str(b.id)&&typeof b.enabled==='boolean')
      const kind=b.kind??'text',effort=b.effort??'auto',prompt=str(b.prompt,800),category=str(b.category,60)
      const m=(await catalog(kind)).find(row=>row.id===b.id)
      check(m&&category&&(!b.prompt||prompt),400,'Verifica modello, categoria e istruzioni (massimo 800 caratteri).')
      check(effort==='auto'||m.efforts.includes(effort),400,'Livello di ragionamento non supportato.')
      if(route==='test')return probe({...m,router:m.id,category,prompt,effort},sender(d,kind))
      const old=one('SELECT * FROM models WHERE id=?',str(b.previous))
      check(!b.previous||old?.kind===kind,409,'Categoria cambiata. Ricarica la console.')
      // Reusing a provider in another category must never reuse its conversation.
      const taken=one('SELECT id FROM models WHERE id=?',m.id)||one('SELECT id FROM turns WHERE model=? LIMIT 1',m.id)
      const id=old?.router===m.id?old.id:taken?m.id+'~'+random(6):m.id
      if(old&&id!==old.id)requireIdleModel(old.id)
      transaction(()=>{
        if(old){
          run('UPDATE models SET id=?,router=?,name=?,category=?,prompt=?,effort=?,enabled=1 WHERE id=?',id,m.id,m.name,category,prompt,effort,old.id)
          run('UPDATE pods SET model=? WHERE model=?',id,old.id)
        }else run('INSERT INTO models(id,router,name,category,prompt,kind,effort) VALUES(?,?,?,?,?,?,?)',id,m.id,m.name,category,prompt,kind,effort)
        run('UPDATE models SET audio=? WHERE id=?',Number(!!m.audio),id)
      })
      return {ok:true}
    }
    if(route==='manage'){
      const pod=device(mac)
      check(pod,404)
      if(b.action==='shared')run('UPDATE pods SET shared=? WHERE mac=?',Number(b.value===true),mac)
      else{
        check(mac!==d.mac,403,'Non puoi disattivare il tuo POD amministratore.')
        revoke(mac)
        if(b.action==='active')run('UPDATE pods SET active=? WHERE mac=?',Number(b.value===true),mac)
        else if(b.action==='pair'){
          const code=random(18)
          run('UPDATE pods SET token=NULL,claim=?,expiry=? WHERE mac=?',hash(code),now()+900000,mac)
          return {code}
        }else check(false)
      }
      return {ok:true}
    }
    check(false,404)
  }
  const server=http.createServer(async(req,res)=>{
    const send=(code,v)=>{res.writeHead(code,{'Content-Type':'application/json'});res.end(JSON.stringify(v))}
    res.setHeader('Cache-Control','no-store')
    res.setHeader('Content-Security-Policy',"default-src 'self'; img-src 'self' data:; base-uri 'none'; frame-ancestors 'none'; form-action 'self'; object-src 'none'")
    res.setHeader('X-Content-Type-Options','nosniff')
    res.setHeader('Referrer-Policy','no-referrer')
    try{
      if(req.method==='GET'&&req.url==='/health')return send(200,{ok:true})
      if(req.method==='GET'&&files.has(req.url)){
        res.writeHead(200,{'Content-Type':(req.url==='/'?'text/html':req.url.endsWith('.css')?'text/css':'text/javascript')+'; charset=utf-8'})
        return res.end(files.get(req.url))
      }
      check(req.method==='POST'&&/^\/api\/[a-z]+$/.test(req.url),404)
      check(!req.headers.origin||req.headers.origin===origin,403)
      const voice=req.url==='/api/voice'
      check(req.headers['content-type']?.split(';')[0]===(voice?'application/octet-stream':'application/json')&&req.headers['x-pod']==='1',403)
      const parts=[];let n=0
      for await(const part of req){n+=part.length;check(n<=(voice?960000:32768),413);parts.push(part)}
      let b
      if(voice){
        check(n>=8000&&n%2===0)
        b={mac:req.headers['x-pod-mac'],model:req.headers['x-pod-model'],pcm:Buffer.concat(parts)}
      }else try{b=JSON.parse(Buffer.concat(parts))}catch{check(false)}
      check(b&&Object.getPrototypeOf(b)===Object.prototype)
      send(200,await api(req.url.slice(5),b,req,res))
    }catch(e){send(e.status||500,{error:e.status?e.message:'Errore interno.'})}
  })
  server.on('close',()=>{clearInterval(gc);db.close()})
  return server
}
if(import.meta.url===pathToFileURL(process.argv[1]).href){
  process.umask(0o077)
  const cfg=JSON.parse(Buffer.from(process.env.POD_CONFIG,'base64url'))
  createApp(cfg).listen(3000,'0.0.0.0')
}
