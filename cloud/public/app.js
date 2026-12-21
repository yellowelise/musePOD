import {searchSelect,clearPickers,setSelection,onSelection} from './search/picker.js'
const $=id=>document.getElementById(id)
const local=location.origin==='http://localhost:8766'
if(local){
  document.title='musePOD · Console locale'
  document.querySelector('.tag').textContent='CONSOLE LOCALE'
  $('welcome').textContent='Console locale'
  $('guide').textContent='Accedi con il MAC e la password locali. Al primo avvio li trovi in %LOCALAPPDATA%\\musePOD\\localhost\\accesso.txt.'
  const simulator=document.createElement('a')
  simulator.href='http://127.0.0.1:8765/#muse'
  simulator.target='_blank'
  simulator.rel='noopener noreferrer'
  simulator.textContent='Apri il simulatore per il codice 2FA ↗'
  simulator.style.color='inherit'
  $('auth').querySelector('.fine').replaceChildren(simulator)
  const apps=simulator.cloneNode()
  apps.href='http://localhost:8765/#apps'
  apps.textContent='Store e Le mie app nel simulatore ↗'
  $('auth').querySelector('.fine').append(document.createElement('br'),apps)
  $('home').querySelector('.intro').append(apps.cloneNode(true))
  $('pairButton').textContent='Configura il POD autonomo via USB'
  $('pairButton').addEventListener('click',event=>{
    event.stopImmediatePropagation()
    location.href='/diretto'
  },true)
}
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
const usd=n=>new Intl.NumberFormat('it-IT',{style:'currency',currency:'USD',maximumFractionDigits:6}).format(n||0)
const keyName={user:'personale',pod:'del POD',system:'di sistema',none:'assente'}
const requestState={pending:'In corso',done:'Completata',unknown:'Esito incerto',removed:'Contenuto rimosso'}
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
  $('guide').textContent=local?'Nel simulatore apri Il mio Muse e premi 2FA sul POD. Inserisci il codice entro 90 secondi.':'Sul dispositivo associato apri 2FA e inserisci qui le sei cifre. Se non hai chiesto tu l’accesso, ignora il codice.'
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
  searchSelect(a.querySelector('select'))
  const b=box('Connessione',me.kind==='physical'?'TriviaPOD fisico':'POD virtuale')
  row(b,'MAC',mac(me.mac))
  row(b,'Chiave OpenRouter',source[me.source],action('Gestisci',()=>switchTab('Chiavi')))
  if(me.model==='muse'){
    box('Muse sul dispositivo','Apri il POD per continuare la conversazione. Le chat di Muse restano sul suo servizio.',true)
    return
  }
  const image=me.models.find(m=>m.id===me.model)?.kind==='image'
  const chat=image?box('Genera un’immagine','Ogni descrizione crea un’immagine a pagamento con la chiave attiva. Il risultato viene salvato nella galleria privata del POD.',true):
    box('Prova il modello','Invia testo a OpenRouter con la chiave attiva. Le conversazioni sono separate per POD e modello.',true)
  const answer=node('div',null,'answer')
  const balance=node('p')
  function showBalance(info){
    balance.textContent='Chiave '+keyName[me.source]+' · '+usd(info.spent)+' nel mese · '+(info.budget?'Soglia '+usd(info.budget):'Nessuna soglia')+(info.missing?' · '+info.missing+' costi ignoti':'')
  }
  if(me.month)showBalance(me)
  chat.append(balance)
  const ask=formFor(image?'Genera e salva':'Invia a OpenRouter',[field('text',image?'Descrivi l’immagine':'Messaggio','textarea')],async body=>{
    answer.textContent=image?'Generazione in corso…':'Attendo la risposta…'
    try{
      const requestId=crypto.randomUUID()
      const result=await api('chat',{...body,model:me.model,requestId})
      if(result.balance&&chat.isConnected){
        Object.assign(me,result.balance)
        showBalance(me)
      }
      answer.textContent=result.reply||requestState[result.status]
      ask.reset()
      if(result.imageId)await preview(answer,result.imageId,body.text)
    }catch(e){answer.textContent=e.message+' Verifica le richieste in Consumi prima di riprovare.'}
  })
  chat.append(ask,answer,action('Cancella la cronologia del modello',async()=>{
    if(confirm('Eliminare i messaggi salvati per questo modello?'))await update('clear',{model:me.model})
  }))
}
async function spending(){
  const c=box('Consumi del POD','Mese UTC. I costi riportati da OpenRouter comprendono anche le prove dei modelli.',true)
  const info=await api('usage')
  if(!c.isConnected)return
  row(c,usd(info.spent)+' · '+info.month,'Chiave attiva '+keyName[me.source]+' · '+info.missing+' richieste senza prezzo comunicato')
  const input=field('budget','Soglia mensile in USD · 0 per disattivare','number')
  Object.assign(input.firstElementChild,{min:0,max:100000,step:'0.01',value:info.budget})
  c.append(formFor('Salva soglia',[input],b=>update('budget',{budget:Number(b.budget)})),
    node('p','La soglia blocca nuovi invii dopo il raggiungimento del totale noto. Una singola risposta può superarla. Per un limite rigido usa anche i controlli del provider.'))
  for(const item of info.rows)row(c,item.model,usd(item.total)+' · '+item.calls+' richieste · chiave '+keyName[item.source])
  const jobs=box('Ultime richieste','Recuperare una risposta già prodotta non avvia una nuova generazione. Se l’esito è incerto verifica anche la galleria.',true)
  jobs.append(action('Aggiorna elenco',()=>switchTab('Consumi')))
  for(const job of info.jobs){
    const pane=node('div',null,'answer')
    row(jobs,job.model,new Date(job.ts).toLocaleString('it-IT')+' · '+requestState[job.status],
      action('Recupera',async()=>{
        const r=await api('recover',{requestId:job.requestId})
        pane.textContent=r.reply||requestState[r.status]
        if(r.imageId)await preview(pane,r.imageId,'Immagine recuperata')
      }))
    jobs.append(pane)
  }
}
async function archive(){
  const c=box('Archivio chat','Conversazioni del POD, incluse le categorie sostituite. Le immagini restano nella galleria.',true)
  const {chats}=await api('archives')
  if(!chats.length)c.append(node('p','Nessuna conversazione salvata.'))
  if(chats.length)chats.unshift({model:null,pairs:chats.reduce((n,r)=>n+r.pairs,0),ts:chats[0].ts})
  for(const {model,pairs,ts} of chats){
    const area=node('div',null,'answer')
    let before=null
    const more=action('Precedenti',async()=>{
      const r=model?await api('archive',{model,before}):await api('history',{all:true,before})
      const page=node('div')
      for(const m of r.messages){
        page.append(node('strong',(m.role==='user'?'Tu · ':'')+(m.model||model)),node('p',m.text))
      }
      before=r.before
      more.hidden=area.hidden||!before
      area.prepend(page)
    })
    more.hidden=area.hidden=true
    const toggle=action(model?'Apri / chiudi':'Storico unico',()=>{
      area.hidden=!area.hidden
      more.hidden=area.hidden||!before
      if(!area.hidden&&!area.childElementCount)more.click()
    })
    const buttons=[toggle]
    if(model)buttons.push(action('Elimina chat',async()=>{
      if(confirm('Eliminare tutti i messaggi di '+model+'?'))await update('erase',{model})
    }))
    row(c,model||'Tutti i modelli',pairs+' scambi · '+new Date(ts).toLocaleString('it-IT'),...buttons)
    c.append(more,area)
  }
}
async function preview(parent,id,prompt){
  const {mime,data}=await api('image',{id})
  const img=node('img'),link=node('a','Scarica immagine')
  img.src=link.href='data:'+mime+';base64,'+data
  img.alt=prompt
  link.download='musePOD-'+id+'.'+mime.split('/')[1]
  parent.append(img,link)
}
async function gallery(){
  const c=box('Galleria del POD','Le immagini restano private anche se cambi modello. Puoi conservarne 30 e scaricare gli originali prima di eliminarli.',true)
  const {images}=await api('images')
  c.append(node('p',images.length+' / 30 immagini'))
  for(const item of images){
    const pane=node('div',null,'answer')
    const open=action('Apri',async()=>{
      if(!pane.childElementCount)await preview(pane,item.id,item.prompt)
      else pane.hidden=!pane.hidden
      open.textContent=pane.hidden?'Apri':'Chiudi'
    })
    row(c,item.prompt,new Date(item.ts).toLocaleString('it-IT')+' · '+item.model,open,action('Elimina',async()=>{
      if(confirm('Eliminare definitivamente questa immagine?'))await update('removeimage',{id:item.id})
    }))
    c.append(pane)
  }
}
function keys(){
  if(local){
    const usb=box('POD autonomo','Le chiavi qui sotto riguardano il simulatore. Per il POD fisico usa una chiave dedicata via USB.')
    usb.append(action('Configura via USB',()=>location.href='/diretto'))
  }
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
  list.append(action(local?'Configura il POD autonomo via USB':'Associa TriviaPOD via USB',()=>local?location.href='/diretto':$('usb').showModal()))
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
  const list=box('Modelli per categoria','Se sostituisci un modello, i POD che lo usano passano al nuovo con una chat separata. Se lo disattivi tornano a Muse.',true)
  const editor=node('div',null,'wide')
  $('view').append(editor)
  for(const m of admin.models){
    row(list,m.category+' · '+m.name,[m.router,m.kind==='text'?'Effort '+m.effort:'Immagine',m.enabled?'Attivo':'Disattivato'].join(' · '),
      action('Modifica e prova',()=>editModel(editor,m.kind,m)),
      action(m.enabled?'Disattiva':'Attiva',async()=>{
        if(!m.enabled||confirm('Riportare a Muse i POD che usano questo modello?'))
          await update('model',{...m,previous:m.id,id:m.enabled?m.id:m.router,enabled:!m.enabled})
      }))
  }
  const buttons=node('div',null,'actions')
  buttons.append(action('+ Categoria testo',()=>editModel(editor,'text')),action('+ Categoria immagini',()=>editModel(editor,'image')))
  list.append(buttons)
}
async function editModel(editor,kind,old){
  const image=kind==='image'
  const c=node('article',null,'box')
  c.append(node('h2',old?'Modifica · '+old.category:'Nuova categoria'),node('p',image?'Modelli per la generazione di immagini. Controlla il prezzo per immagine su OpenRouter.':'Prezzi indicativi in USD per milione di token in ingresso e in uscita.'))
  clearPickers(editor)
  editor.replaceChildren(c)
  editor.scrollIntoView({block:'start'})
  const {models}=await api('catalog',{kind})
  if(!c.isConnected)return
  const options=models.sort((a,b)=>a.name.localeCompare(b.name)).map(m=>[m.id,m.name+(image?'':' · $'+Number(m.input.toFixed(4))+' / $'+Number(m.output.toFixed(4)))])
  const selected=old&&models.find(m=>m.id===old.router)
  if(!selected)options.unshift(['',old?'Modello non disponibile. Scegline un altro':'Scegli un modello'])
  const choice=select('id','Modello OpenRouter',options,selected?.id||'')
  const category=field('category','Categoria'),prompt=field('prompt',image?'Stile facoltativo':'Istruzioni facoltative','textarea')
  category.firstElementChild.maxLength=60
  category.firstElementChild.value=old?.category||''
  prompt.firstElementChild.required=false
  prompt.firstElementChild.maxLength=800
  prompt.firstElementChild.value=old?.prompt||''
  const effort=select('effort','Ragionamento · effort',[])
  const status=node('p'),output=node('div',null,'checks')
  output.setAttribute('aria-live','polite')
  const data=b=>({...b,previous:old?.id,kind,enabled:true})
  const form=formFor(old&&!old.enabled?'Salva e attiva':'Salva categoria',[category,choice,effort,prompt,status],b=>update('model',data(b)))
  function settings(){
    const m=models.find(m=>m.id===choice.firstElementChild.value)
    const values=m?.efforts||[]
    const input=effort.firstElementChild
    input.replaceChildren(new Option('Automatico'+(m?.defaultEffort?' · '+m.defaultEffort:''),'auto'),...values.map(v=>new Option(v==='none'?'Disattivato':v,v)))
    setSelection(input,old?.router===m?.id&&values.includes(old?.effort)?old.effort:'auto')
    effort.hidden=!values.length
    status.textContent=m?[m.id,image?'Immagine':!values.length?'Effort non configurabile':'Effort configurabile',m.format?'JSON · '+m.format:''].filter(Boolean).join(' · '):''
  }
  onSelection(choice.firstElementChild,settings)
  settings()
  let version=0
  form.oninput=()=>{version++;output.replaceChildren()}
  const test=action(image?'Prova generazione':'Prova testo e JSON',async()=>{
    if(!form.reportValidity())return
    const current=version
    output.textContent='Prova in corso…'
    try{
      const result=await api('test',data(Object.fromEntries(new FormData(form))))
      if(current!==version)return
      output.replaceChildren(node('p',result.task+(result.expected?' · Atteso «'+result.expected+'»':'')))
      for(const r of result.rows){
        const label={text:'Testo',image:'Immagine',json_schema:'Schema JSON',json_object:'Oggetto JSON',prompt:'JSON da istruzioni'}[r.type]
        const summary=[r.ok?'Superato':'Da verificare',r.valid===false?'JSON non conforme':r.valid?'JSON conforme':'',r.ms+' ms',r.tokens!=null?r.tokens+' token':'',typeof r.cost==='number'?'$'+Number(r.cost.toFixed(7)):''].filter(Boolean)
        row(output,label+' · '+summary.join(' · '),r.sample)
      }
    }catch(e){if(current===version)output.textContent=e.message}
  })
  const warning=me.source==='none'?'Configura una chiave per eseguire le prove.':
    'Prova a pagamento con la chiave '+({system:'di sistema',user:'utente',pod:'del POD'}[me.source])+'. '+(image?'Genera e scarta una sola immagine.':'Due richieste di esempio verificano testo e JSON.')+' La prova non cambia la configurazione.'
  form.lastChild.before(node('p',warning),test,output)
  form.append(action('Annulla',()=>{clearPickers(editor);editor.replaceChildren()}))
  c.append(form)
  searchSelect(choice.firstElementChild,'Cerca per nome, provider o ID')
  searchSelect(effort.firstElementChild,'Cerca livello di ragionamento')
  editor.scrollIntoView({block:'start'})
}
function switchTab(name){
  tab=name
  const views={'Il mio POD':personal,'Galleria':gallery,'Archivio':archive,'Consumi':spending,'Chiavi':keys,'Dispositivi':accounts}
  if(admin)views['Modelli AI']=models
  $('tabs').replaceChildren(...Object.keys(views).map(n=>action(n,()=>switchTab(n),n===tab?'active':'ghost')))
  clearPickers($('view'))
  $('view').replaceChildren()
  run(null,views[tab])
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
