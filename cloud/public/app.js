const $=id=>document.getElementById(id)
let me,admin,tab='Il mio POD',ticket,noticeTimer
function notify(message){
  clearTimeout(noticeTimer)
  $('notice').textContent=message
  $('notice').hidden=false
  noticeTimer=setTimeout(()=>$('notice').hidden=true,5000)
}
async function api(action,body={}){
  const res=await fetch('/api/'+action,{method:'POST',headers:{'Content-Type':'application/json','X-Pod':'1'},body:JSON.stringify(body)})
  const data=await res.json()
  if(res.status===401&&me)location.reload()
  if(!res.ok)throw Error(data.error||'Servizio non disponibile.')
  return data
}
async function run(button,fn){
  if(button?.disabled)return
  if(button)button.disabled=true
  try{await fn()}catch(err){notify(err.message)}finally{if(button)button.disabled=false}
}
function submit(form,fn){
  form.onsubmit=e=>{
    e.preventDefault()
    run(e.submitter,()=>fn(Object.fromEntries(new FormData(form))))
  }
}
function node(tag,text,cls){
  const el=document.createElement(tag)
  if(text)el.textContent=text
  if(cls)el.className=cls
  return el
}
const mac=s=>s.match(/../g).join(':')
const action=(text,fn,cls='ghost')=>{
  const btn=node('button',text,cls)
  btn.type='button'
  btn.onclick=()=>run(btn,fn)
  return btn
}
const field=(name,label,type='text',placeholder='')=>{
  const l=node('label',label)
  const el=node(type==='select'?'select':type==='textarea'?'textarea':'input')
  if(el.tagName==='INPUT')el.type=type
  el.name=name;el.required=true;el.placeholder=placeholder
  l.append(el)
  return l
}
const formFor=(caption,fields,fn)=>{
  const form=node('form')
  form.append(...fields,node('button',caption))
  submit(form,fn)
  return form
}
const box=(title,desc,wide=false)=>{
  const div=node('article',null,wide?'box wide':'box')
  div.append(node('h2',title),node('p',desc))
  $('view').append(div)
  return div
}
function row(parent,title,description,...buttons){
  const r=node('div',null,'row'),l=node('div'),a=node('div',null,'actions')
  l.append(node('h3',title),node('p',description))
  a.append(...buttons);r.append(l,a);parent.append(r)
}
function select(name,label,options,chosen){
  const l=field(name,label,'select')
  for(const [id,title] of options)l.firstElementChild.add(new Option(title,id,false,id===chosen))
  return l
}
submit($('login'),async body=>{
  const {challenge}=await api('login',body)
  ticket={mac:body.mac,challenge}
  $('login').reset();$('login').hidden=true
  $('step').textContent='02 / 02　 VERIFICA'
  $('welcome').textContent='Controlla il POD'
  $('guide').textContent='Sul dispositivo associato apri 2FA e inserisci qui le sei cifre. Se non hai chiesto tu l’accesso, ignora il codice.'
  $('verify').hidden=false
  $('verify').elements.code.focus()
})
submit($('verify'),async({code})=>{await api('verify',{...ticket,code});location.reload()})
$('back').onclick=()=>location.reload()
$('logout').onclick=()=>run($('logout'),async()=>{await api('logout');location.reload()})
$('done').onclick=()=>$('result').close()
$('result').onclose=()=>$('credentials').textContent=''
function reveal({initial,code},address){
  $('instructions').textContent='Inserisci il codice di abbinamento nel dispositivo. La password serve solo per il portale.'
  $('credentials').textContent=['MAC  '+address,initial?'Password iniziale  '+initial:'','Abbinamento  '+code].filter(Boolean).join('\n\n')
  $('result').showModal()
}
async function update(route,body){
  await api(route,body)
  await refresh()
  notify('Modifiche salvate')
}
function personal(){
  const source={user:'Personale',pod:'Privata del POD',system:'Di sistema',none:'Da impostare'}
  const a=box('Provider AI','Muse è il provider iniziale. Il cambio vale per questo dispositivo.')
  a.append(formFor('Salva preferenza',[select('model','Modello', [['muse','Muse · predefinito'],...me.models.map(m=>[m.id,m.category+' · '+m.name])],me.model)],b=>update('choose',b)))
  const b=box('Connessione',me.kind==='physical'?'TriviaPOD fisico':'POD virtuale')
  row(b,'MAC',mac(me.mac))
  row(b,'Chiave OpenRouter',source[me.source],action('Gestisci',()=>switchTab('Chiavi')))
  if(me.model==='muse'){
    box('Muse sul dispositivo','Apri il POD per continuare la conversazione. Le chat di Muse restano sul suo servizio.',true)
    return
  }
  const chat=box('Prova il modello','Invia testo a OpenRouter con la chiave attiva. Le conversazioni sono separate per POD e modello.',true)
  const answer=node('div',null,'answer')
  const ask=formFor('Invia a OpenRouter',[field('text','Messaggio','textarea')],async body=>{
    const result=await api('chat',{...body,model:me.model})
    answer.textContent=result.reply
    ask.reset()
  })
  chat.append(ask,answer,action('Cancella la cronologia del modello',async()=>{
    if(confirm('Eliminare i messaggi salvati per questo modello?'))await update('clear',{})
  }))
}
function keys(){
  for(const [scope,title,has] of [['pod','Questo POD',me.hasPod],['user','Il mio account',me.hasUser],...(admin?[['system','Sistema',admin.system]]:[])]){
    const c=box(title,has?'Chiave configurata. Per sicurezza il valore non viene mostrato.':'Nessuna chiave configurata.')
    const key=field('key','Chiave OpenRouter','password','sk-or-…')
    key.firstElementChild.autocomplete='off'
    const form=formFor(has?'Sostituisci':'Salva chiave',[key],async data=>{
      form.reset()
      await update('key',{scope,...data})
    })
    if(has)form.append(action('Rimuovi',async()=>{if(confirm('Rimuovere la chiave? Verrà usata la successiva disponibile.'))await update('key',{scope,key:''})}))
    c.append(form)
  }
  box('Priorità delle chiavi','Il POD usa prima la propria chiave, poi quella dell’account e infine quella di sistema se autorizzata. Se la chiave scelta fallisce, la richiesta si ferma. Imposta i limiti di spesa nel pannello OpenRouter.')
}
function accounts(){
  const list=box('Dispositivi',admin?'Gestisci accessi e uso della chiave di sistema.':'Dispositivi associati al tuo spazio.',true)
  list.append(action('Associa TriviaPOD via USB',()=>$('usb').showModal()))
  for(const d of admin?.pods||me.pods){
    const opts=[]
    const manage=(action,value)=>update('manage',{action,value,mac:d.mac})
    if(admin){
      opts.push(action(d.shared?'Revoca chiave di sistema':'Abilita chiave di sistema',()=>manage('shared',!d.shared)))
      if(d.mac!==me.mac){
        opts.push(action(d.active?'Sospendi':'Riattiva',()=>manage('active',!d.active)))
        if(d.active)opts.push(action('Riassocia',async()=>{
          if(!confirm('Invalidare subito la credenziale attuale di questo dispositivo?'))return
          reveal(await api('manage',{mac:d.mac,action:'pair'}),mac(d.mac))
          await refresh()
        }))
      }
    }
    const status=!d.active?'Sospeso':!d.paired?'Da associare':d.seen?'Ultimo contatto '+new Date(d.seen).toLocaleString('it-IT'):'Associato'
    row(list,d.label+' · '+mac(d.mac),[d.kind==='physical'?'Fisico':'Virtuale',status,d.model,d.calls+' risposte'].join(' · '),...opts)
  }
  const c=box('Registra POD','Usa il MAC Wi-Fi della scheda oppure il MAC mostrato nel simulatore. Consegna il codice al proprietario del POD.')
  const fields=[field('label','Nome'),field('mac','Indirizzo MAC','text','02:AB:CD:12:34:56'),select('kind','Tipo',[['physical','Fisico'],['virtual','Virtuale']])]
  if(admin)fields.push(select('owner','Spazio',[['new','Nuovo account'],['mine','Il mio account']]))
  c.append(formFor('Genera codice',fields,async b=>{
    reveal(await api('add',{...b,linked:!admin||b.owner==='mine'}),b.mac)
    await refresh()
  }))
  const pass=box('Password','Usa almeno 14 caratteri. Tutte le sessioni dell’account verranno chiuse.')
  const pw=field('password','Nuova password','password')
  pw.firstElementChild.autocomplete='new-password'
  pass.append(formFor('Cambia password',[pw],async b=>{await api('password',b);location.reload()}))
}
function models(){
  const list=box('Modelli consentiti','Muse resta sempre disponibile. Se disattivi un modello, i POD che lo usano tornano a Muse.',true)
  for(const m of admin.models)row(list,m.category+' · '+m.name,m.id,action(m.enabled?'Disattiva':'Attiva',async()=>{
    if(!m.enabled||confirm('Riportare a Muse i POD che usano questo modello?'))await update('model',{...m,enabled:!m.enabled})
  }))
  const c=box('Catalogo OpenRouter','Modelli con ingresso e uscita testuali. Prezzi indicativi in dollari per milione di token, ingresso e uscita.',true)
  c.append(action('Carica il catalogo',async()=>{
    const {models}=await api('catalog')
    const options=models.sort((a,b)=>a.name.localeCompare(b.name)).map(m=>[m.id,m.name+' · $'+Number(m.input.toFixed(4))+' / $'+Number(m.output.toFixed(4))])
    c.lastChild.remove()
    const prompt=field('prompt','Istruzioni facoltative','textarea')
    prompt.firstElementChild.required=false
    c.append(formFor('Abilita o aggiorna',[select('id','Modello',options),field('category','Categoria'),prompt],b=>update('model',{...b,enabled:true})))
  }))
}
function switchTab(name){
  tab=name
  const views={'Il mio POD':personal,'Chiavi':keys,'Dispositivi':accounts}
  if(admin)views['Modelli AI']=models
  $('tabs').replaceChildren(...Object.keys(views).map(n=>action(n,()=>switchTab(n),n===tab?'active':'ghost')))
  $('view').replaceChildren()
  views[tab]()
}
async function refresh(){
  me=await api('me')
  if(me.admin)admin=await api('admin')
  $('auth').hidden=true
  $('home').hidden=$('account').hidden=false
  $('role').textContent=admin?'Superadmin':'Account'
  $('identity').textContent=mac(me.mac)
  $('label').textContent=me.label
  switchTab(tab)
}
refresh().catch(e=>{$('auth').hidden=false;if(e.message!=='Accesso richiesto.')notify(e.message)})
