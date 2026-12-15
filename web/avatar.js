import {api} from './live.js'

const $=id=>document.getElementById(id)
const view=crypto.randomUUID()
const labels={
  idle:'Riposo',waking:'Risveglio',working:'Lavoro',making_something:'Creazione',
  waiting_for_subagents:'Attesa',milestone_level_up:'Traguardo',
  connecting:'Connessione',call_idle:'Ascolto'
}
const preview=$('preview'),personal=$('personal'),animate=$('animate'),watch=$('watch'),theme=$('theme')
const heading=$('museName'),panel=$('live')
const size=$('avatarSize')
let profile={},info={},active=false,syncing=false,nextSync=0,epoch=0
let once='',until=0,woke=false,played=''
try{
  personal.checked=localStorage.getItem('musepod.avatar')!=='pixel'
  animate.checked=localStorage.getItem('musepod.animation')!=='off'
  theme.value=localStorage.getItem('musepod.theme')==='light'?'light':'dark'
  size.value=localStorage.getItem('musepod.size')||size.defaultValue
}catch{}
$('avatarPercent').value=size.value+'%'
size.oninput=()=>{
  $('avatarPercent').value=size.value+'%'
  try{localStorage.setItem('musepod.size',size.value)}catch{}
}

function identify(){
  const enabled=active&&personal.checked
  heading.textContent=enabled&&profile.name||'Il mio Muse'
  heading.classList.toggle('synced',!!(enabled&&profile.color))
  panel.style.setProperty('--muse-color',enabled&&profile.color||'#2458df')
  $('motionOptions').hidden=!enabled
  $('refreshAvatar').disabled=!enabled||syncing
  preview.disabled=!animate.checked||!profile.clips?.length
  watch.disabled=!animate.checked
}

function describe(){
  if(!personal.checked){
    $('avatarNote').textContent='Personaggio animato in pixel art.'
    return
  }
  const n=profile.clips?.length||0
  let text='Ritratto sincronizzato con l’app.'
  if(animate.checked&&profile.total){
    const progress=n+' di '+profile.total+' animazioni'
    if(profile.loading)text='Sincronizzazione in corso · '+progress
    else if(n<profile.total)text=progress+' disponibili. Puoi riprovare con Sincronizza.'
    else text=n+' animazioni sincronizzate'+(labels[played]?' · '+labels[played]:'')
    if(watch.checked)text+=info.watching?' · Attività attiva':' · In attesa dell’attività'
  }
  $('avatarNote').textContent={
    ready:text, pending:'Muse sta preparando il ritratto…',
    missing:'Nessun ritratto disponibile. Controlla l’avatar nell’app.',
    unsupported:'Questa sessione Muse non consente di leggere l’avatar.',
    offline:'In attesa di Muse…'
  }[profile.avatar]||(profile.available?'Aggiornamento non riuscito. Resta il ritratto precedente.':'Avatar non disponibile. Riprova tra poco.')
}

async function sync(force=false){
  if(!active||!personal.checked||syncing||(!force&&(document.hidden||Date.now()<nextSync)))return
  const ticket=epoch
  syncing=true
  identify()
  if(force||!profile.available)$('avatarNote').textContent='Sincronizzazione in corso…'
  let result
  try{
    result=await api('avatar',JSON.stringify({force,theme:theme.value,animate:animate.checked,watch:watch.checked&&animate.checked}))
  }catch{result={...profile,avatar:'error'}}
  syncing=false
  if(ticket!==epoch){identify();return sync()}
  nextSync=Date.now()+(result.loading?1500:({pending:6500,offline:3000,error:30000}[result.avatar]||(watch.checked?20000:60000)))
  if(result.generation!==profile.generation){
    once=played=''
    woke=false
  }
  profile=result
  const selection=preview.value
  preview.replaceChildren(new Option('Automatica',''))
  for(const kind of profile.clips||[]){
    if(labels[kind])preview.add(new Option(labels[kind],kind))
  }
  if(profile.clips?.includes(selection))preview.value=selection
  identify()
  describe()
}

function unwatch(){
  if(watch.checked)api('unwatch').catch(()=>{})
  watch.checked=false
}
export function updateProfile(enabled,status){
  info=status
  if(active!==enabled){
    active=enabled
    epoch++
    nextSync=0
    if(!enabled){unwatch();profile={};once=played='';woke=false}
    identify()
  }
  if(active){
    if(!syncing&&profile.avatar)describe()
    sync()
  }
}
export function previewMotion(kind){
  if(!active||!personal.checked||!animate.checked)return
  once=kind
  until=performance.now()+(kind==='call_idle'?8000:5000)
}
export function frameHeaders(held,busy){
  const headers={'X-Muse-View':view}
  if(!active||!personal.checked||!profile.available)return headers
  headers['X-Muse-Avatar']='personal'
  headers['X-Muse-Size']=size.value
  headers['X-Muse-Theme']=profile.theme
  headers['X-Muse-Generation']=profile.generation
  if(!animate.checked)return headers
  if(!woke&&profile.clips?.includes('waking')){
    woke=true
    if(!once&&!busy&&!held)previewMotion('waking')
  }
  if(once&&performance.now()>=until){once='';preview.value=''}
  let kind=watch.checked&&info.watching?info.activity:'idle'
  if(once)kind=once
  if(held||busy){
    once=''
    preview.value=''
    kind=held?'call_idle':(info.turn||'working')
  }
  headers['X-Muse-Motion']=kind||'idle'
  return headers
}
export function rendered(response){
  const kind=response.headers.get('X-Muse-Motion')
  if(active&&kind!==played){
    played=kind
    if(profile.avatar&&!syncing)describe()
  }
}
export function museName(){return active&&personal.checked&&profile.name||'Muse'}

preview.onchange=()=>previewMotion(preview.value)
for(const field of [personal,theme,animate,watch]){
  field.onchange=()=>{
    try{
      localStorage.setItem('musepod.avatar',personal.checked?'personal':'pixel')
      localStorage.setItem('musepod.animation',animate.checked?'on':'off')
      localStorage.setItem('musepod.theme',theme.value)
    }catch{}
    if(!personal.checked||!animate.checked)unwatch()
    if(field===theme||field===personal){profile={};woke=false}
    epoch++
    nextSync=0
    identify()
    describe()
    sync()
  }
}
$('refreshAvatar').onclick=()=>sync(true)
document.addEventListener('visibilitychange',()=>{
  if(!document.hidden){nextSync=0;sync()}
})
