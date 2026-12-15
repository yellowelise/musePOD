import {updateProfile,frameHeaders,rendered,previewMotion,museName} from './avatar.js'
import {closeHistory} from './history.js'
import {searchSelect,setSelection,onSelection} from './search/picker.js'
const $=id=>document.getElementById(id)
const canvas=$('screen'), ctx=canvas.getContext('2d',{alpha:false})
let queue=[], held=false, asleep=false, sound=true, volume=60, zoom=100, timer, mode='idle'
const send=(...commands)=>queue.push(...commands)
function state(label,...commands){
  $('state').textContent=label
  send(...commands)
}
function scene(name){
  clearTimeout(timer)
  held=asleep=false
  mode=name
  $('sleep').textContent='Standby'
  $('btnB').classList.remove('pressed')
  send('reset','battery='+$('battery').value,'usb='+Number($('usb').checked),'charging='+Number($('usb').checked),'volume='+volume,'speaker='+Number(sound))

  if(name==='offline')state('SENZA RETE','wifi=no_network','link=offline','caption=Wi-Fi non disponibile')
  if(name==='error')state('ERRORE','face=error','caption=Connessione interrotta')
  if(name==='idle')state('PRONTO')
}
function down(){
  if(real)return micDown()
  if(held||asleep)return
  if(mode!=='idle')return state('SELEZIONA PRONTO')
  clearTimeout(timer)
  held=true
  $('btnB').classList.add('pressed')
  state('ASCOLTO','face=listening','level=0.65','caption=')
}
function up(){
  if(real)return micUp(true)
  if(!held)return
  held=false
  $('btnB').classList.remove('pressed')
  state('ELABORAZIONE','level=0','face=thinking')
  timer=setTimeout(()=>{
    state('RISPOSTA','face=speaking','level=0.5','caption='+$('reply').value)
    timer=setTimeout(()=>state('PRONTO','face=idle','level=0'),4500)
  },950)
}
for(const b of [$('btnB'),$('talk')]){
  b.onpointerdown=e=>{b.setPointerCapture(e.pointerId);down()}
  b.onpointercancel=()=>{if(real)micUp(false)}
  b.onlostpointercapture=up
}
$('btnA').onclick=$('sound').onclick=()=>{
  sound=!sound
  if(!sound)window.speechSynthesis?.cancel()
  if(sound&&!volume){volume=60;send('volume='+volume)}
  send('speaker='+Number(sound))
  $('sound').textContent=sound?'Audio attivo':'Audio muto'
}
$('pwr').onclick=$('sleep').onclick=()=>{
  if(real)return
  up(); clearTimeout(timer)
  asleep=!asleep
  $('sleep').textContent=asleep?'Riattiva':'Standby'
  state(asleep?'STANDBY':'ATTIVO','face=idle','asleep='+Number(asleep))
}
onkeydown=e=>{
  if($('historyDialog').open||e.target.closest('input,select,.select2-container')||e.repeat)return
  if(e.code==='Space'){e.preventDefault();down()}
  if(e.code==='KeyA')$('sound').click()
  if(e.code==='KeyP')$('sleep').click()
}
onkeyup=e=>{if(!$('historyDialog').open&&!e.target.closest('input,select,.select2-container')&&e.code==='Space')up()}
onblur=()=>real?micUp(false):up()
$('battery').oninput=e=>{$('pct').value=e.target.value+'%';send('battery='+e.target.value)}
$('usb').onchange=e=>send('usb='+Number(e.target.checked),'charging='+Number(e.target.checked))
document.querySelectorAll('[data-mode]').forEach(b=>b.onclick=()=>scene(b.dataset.mode))
$('restart').onclick=()=>switchMode(real)
$('full').onclick=()=>document.fullscreenElement?document.exitFullscreen():document.querySelector('.stage').requestFullscreen()
for(const [id,n] of [['plus',10],['minus',-10]])$(id).onclick=()=>{
  zoom=Math.max(60,Math.min(140,zoom+n))
  $('size').textContent=zoom+'%'
  $('pod').style.setProperty('--zoom',zoom/100)
}
let points=[],pointer=null,streaming=false
function point(e){
  const r=canvas.getBoundingClientRect()
  return [e.clientX-r.left,e.clientY-r.top].map(v=>Math.max(0,Math.min(465,Math.floor(v*466/r.width))))
}
function flushStroke(up=false){
  if(!points.length&&!up)return
  const stride=Math.ceil(points.length/18)
  const path=points.filter((_,i)=>i%stride===0||i===points.length-1)
  if(up)path.push('up')
  send('stroke='+path.join(';'))
  points=[]
}
canvas.onpointerdown=e=>{
  if(pointer!==null)return
  pointer=e.pointerId
  canvas.setPointerCapture(pointer)
  points=[point(e)]
}
canvas.onpointermove=e=>{
  if(pointer!==e.pointerId||asleep)return
  const p=point(e)
  if(!streaming){
    const [x,y]=points[0]
    // Stream rim turns while the finger is down. Keep taps and centre swipes
    // on the existing single-request path.
    streaming=Math.hypot(x-233,y-233)>=186&&Math.hypot(x-p[0],y-p[1])>=16
  }
  points.push(p)
}
canvas.onpointerup=e=>{
  if(pointer!==e.pointerId)return
  pointer=null
  if(asleep){points=[];streaming=false;return $('sleep').click()}
  points.push(point(e))
  if(!streaming&&new Set(points.map(String)).size<3){
    previewMotion('waking')
    send('tap='+point(e))
    points=[]
  }else flushStroke(true)
  streaming=false
}
canvas.onpointercancel=canvas.onlostpointercapture=e=>{
  if(pointer!==e.pointerId)return
  if(streaming)send('stroke=up')
  pointer=null
  streaming=false
  points=[]
}
async function render(){
  const start=performance.now()
  if(!document.hidden){
    try{
      const headers=frameHeaders(held,busy)
      if(streaming)flushStroke()
      headers['X-Muse-Chat']=!real?'demo':pod?'usb':alternate()?'ai-'+cloudModel:'live'
      const response=await fetch('/frame',{method:'POST',headers,body:JSON.stringify(queue.splice(0))})
      if(!response.ok)throw Error(response.status)
      ctx.putImageData(new ImageData(new Uint8ClampedArray(await response.arrayBuffer()),466,466),0,0)
      rendered(response)
      const audio=response.headers.get('X-Muse-Audio')
      if(audio&&!queue.some(command=>command.startsWith('speaker='))){
        const [level,enabled]=audio.split(' ').map(Number)
        volume=level
        canvas.dataset.volume=String(level)
        if(sound&&!enabled)window.speechSynthesis?.cancel()
        sound=!!enabled
        const label=sound?'Audio attivo':'Audio muto'
        if($('sound').textContent!==label)$('sound').textContent=label
        $('sound').title='Volume '+level+'%'
      }
      const reader=response.headers.get('X-Muse-Reader')
      if(reader)canvas.dataset.reader=reader
      else delete canvas.dataset.reader
      canvas.style.opacity=asleep?0:1
      if(asleep||reader)closeImage()
    }catch(err){
      state('RICONNESSIONE')
      await new Promise(resolve=>setTimeout(resolve,1500))
      if(!real)scene('idle')
    }
  }
  setTimeout(render,Math.max(0,40-performance.now()+start))
}
fetch('/install/boards.json').then(r=>{if(r.ok)document.querySelector('a').hidden=false})
scene('idle')
import {Pod} from './usb.js'
let pod=null,opening=false
import {api,record} from './live.js'
let real=false, online=false, busy=false, capture, serial=0, polling, previous=''
let cloudModel='muse',cloudName='',cloudBusy=false,cloudTimer,codeTimer,codeEpoch=0
const alternate=()=>real&&!pod&&cloudModel!=='muse'
function closeImage(){
  const image=$('podImage')
  if(!image.hidden){image.hidden=true;image.removeAttribute('src')}
}
$('podImage').onclick=closeImage
$('podImage').onkeydown=e=>{if(['Enter',' ','Escape'].includes(e.key))closeImage()}
async function showImage(id){
  const result=await api('cloud/image',JSON.stringify({id}))
  if(!result.data||!['image/png','image/jpeg','image/webp'].includes(result.mime))throw Error('Apri la galleria della console per vedere l’immagine.')
  const img=new Image()
  img.className='generated'
  img.src='data:'+result.mime+';base64,'+result.data
  img.alt='Immagine generata · tocca per vederla sul POD'
  img.onclick=()=>{$('podImage').src=img.src;$('podImage').hidden=false}
  await img.decode()
  $('log').append(img)
  $('log').scrollTop=$('log').scrollHeight
  img.onclick()
}
function hideCode(){
  ++codeEpoch
  clearTimeout(codeTimer)
  $('podCode').hidden=true
  $('digits').textContent=$('expiry').textContent=''
}
$('hideCode').onclick=hideCode
document.addEventListener('visibilitychange',()=>{if(document.hidden)hideCode()})
$('showCode').onclick=async()=>{
  hideCode()
  const epoch=codeEpoch
  $('podCode').hidden=false
  $('expiry').textContent='Attendo la richiesta di accesso…'
  const until=Date.now()+90000
  async function poll(){
    const r=await api('cloud/otp').catch(()=>({error:'Servizio non disponibile.'}))
    if(epoch!==codeEpoch)return
    if(r.error){$('expiry').textContent=r.error;return}
    if(r.otp){
      $('digits').textContent=r.otp.code
      $('expiry').textContent='Scade tra '+r.otp.seconds+' s · Non condividerlo'
    }else if($('digits').textContent||Date.now()>until)return hideCode()
    codeTimer=setTimeout(poll,1800)
  }
  poll()
}
async function loadCloud(){
  if(!real||pod||busy||held||cloudBusy)return
  cloudBusy=true
  try{
    const info=await api('cloud/info')
    if(!real||pod||busy||held)return
    if(!info.mac&&!info.error)return
    if(info.mac)$('cloudMac').textContent='MAC  '+info.mac.match(/../g).join(':')
    $('claimPod').hidden=!(info.paired===false||info.pair)
    $('showCode').disabled=!$('claimPod').hidden
    if(info.error){$('cloudNote').textContent=info.error;return}
    const models=info.models||[]
    const options=[new Option('Muse · predefinito','muse'),...models.map(m=>new Option(m.category+' · '+m.name,m.id))]
    if((document.activeElement!==$('provider')&&!$('podProvider').querySelector('.select2-container--open'))||cloudModel!==info.model){
      $('provider').replaceChildren(...options)
      setSelection($('provider'),info.model)
    }
    if(cloudModel!==info.model){
      closeImage()
      closeHistory()
      $('log').replaceChildren()
      $('message').value=''
      previous=''
      cloudModel=info.model
      cloudName=models.find(m=>m.id===cloudModel)?.name||''
      $('historyDialog').dataset.ai=cloudName
      clearTimeout(timer)
      if(canvas.dataset.reader)send('reset')
      send('face=idle','level=0','caption=')
      check()
    }
    const active=models.find(m=>m.id===cloudModel)
    const purpose=active?.kind==='image'?'immagini a pagamento · salvate in Galleria':'chat di testo'
    $('cloudNote').textContent=alternate()?(info.source==='none'?'Configura una chiave su Console POD.':'OpenRouter · '+purpose+' · chiave '+({system:'di sistema',user:'utente',pod:'del POD'}[info.source]||'')):''
  }catch{$('cloudNote').textContent='Console non raggiungibile.'}
  finally{cloudBusy=false;controls()}
}
searchSelect($('provider'))
onSelection($('provider'),async e=>{
  if(held||busy||pod||cloudBusy){setSelection(e.target,cloudModel);return}
  cloudBusy=true
  e.target.disabled=true
  try{
    const result=await api('cloud/choose',JSON.stringify({model:e.target.value}))
    if(result.error)throw Error(result.error)
    e.target.blur()
    cloudBusy=false
    await loadCloud()
  }catch(err){$('cloudNote').textContent=err.message}
  finally{cloudBusy=false;setSelection(e.target,cloudModel);controls()}
})
$('claimPod').onsubmit=async e=>{
  e.preventDefault()
  const input=e.target.querySelector('input'),code=input.value.trim()
  input.value=''
  const r=await api('cloud/claim',JSON.stringify({code})).catch(()=>({error:'Console non disponibile.'}))
  if(r.error)$('cloudNote').textContent=r.error
  else await loadCloud()
}
function line(who,msg){
  const row=document.createElement('div')
  const name=document.createElement('strong')
  if(who==='Muse')row.className='museReply'
  name.textContent=(who==='Muse'?(alternate()?cloudName:museName()):who)+' · '
  row.append(name,document.createTextNode(msg))
  $('log').append(row)
  $('log').scrollTop=$('log').scrollHeight
}
function controls(){
  $('openHistory').disabled=held
  $('provider').disabled=busy||held||!!pod
  $('podProvider').hidden=!!pod
  $('talk').disabled=real&&(!online||busy||!!pod||alternate())
  $('voiceHelp').hidden=!!pod||alternate()
  $('plug').disabled=busy||opening
  $('real').disabled=$('demo').disabled=busy||held||opening||!!pod
  $('restart').disabled=!!pod||opening||busy
  $('sleep').disabled=real
  $('message').disabled=busy||held
  $('chat').querySelector('button').disabled=busy||held

}
function statusView(info){
  if(!real||opening)return
  // The portrait belongs to the paired Muse session, whichever model replies.
  const museConnected=info.state==='online'&&!pod
  $('portrait').hidden=!museConnected
  updateProfile(museConnected,info)
  if(pod)info={state:'online',note:'TriviaPOD collegato via USB'}
  if(alternate())info={state:'online',note:'OpenRouter · '+cloudName}
  $('usbPanel').hidden=!pod&&(alternate()||!['online','offline'].includes(info.state))
  $('connection').textContent=info.note
  online=info.state==='online'
  $('setup').hidden=info.state!=='offline'
  $('cancel').hidden=info.state!=='pairing'
  $('session').hidden=!online
  $('openHistory').hidden=!!pod
  if(!online||pod)closeHistory()
  const pairing=info.state==='pairing'
  const stage=pairing?info.phase:info.state
  $('adapter').textContent=info.bluez?'BlueZ pronto.':'Attiva il Bluetooth di Windows.'
  $('androidHelp').hidden=info.bluez||!['offline','broadcast','partial'].includes(stage)
  const label={broadcast:info.bluez?'BLE BLUEZ':'BLE WINDOWS',partial:'BLE PARZIALE',phone:'TELEFONO CONNESSO',starting:'AVVIO BLUETOOTH'}[stage]
  $('discovery').hidden=!pairing
  $('broadcast').textContent=pairing?label+(info.seconds?' · '+info.seconds+' s':''):''
  if(previous!==stage&&!busy&&!held){
    if(pairing)state(label,'face=idle','link=offline','caption='+(stage==='broadcast'?'Apri Muse':label))
    else if(online)state(alternate()?'OPENROUTER':'MUSE ONLINE','face=idle','link=online','caption=')
    else state('MUSE OFFLINE','face=idle','link=offline','caption=Collega Muse')
  }
  previous=stage
  controls()
}
async function check(action='status',body=''){
  try{statusView(await api(action,body))}
  catch{statusView({state:'offline',note:'Server locale non disponibile.'})}
}
function switchMode(useMuse){
  if(pod||opening||((held||busy)&&real))return
  closeImage()
  closeHistory()
  hideCode()
  clearInterval(cloudTimer)
  clearInterval(polling)
  if(real&&!useMuse&&!$('cancel').hidden)api('cancel').catch(()=>{})
  real=useMuse
  updateProfile(false,{})
  history.replaceState(null,'',real?'#muse':'#demo')
  $('real').setAttribute('aria-pressed',String(real))
  $('demo').setAttribute('aria-pressed',String(!real))
  $('live').hidden=!real
  $('intro').hidden=$('examples').hidden=real
  $('token').value=''
  scene('idle')
  previous=''
  online=false
  controls()
  if(real){
    check()
    loadCloud()
    cloudTimer=setInterval(loadCloud,20000)
    polling=setInterval(()=>check(),2500)
  }else window.speechSynthesis?.cancel()
}
$('demo').onclick=()=>switchMode(false)
$('real').onclick=()=>switchMode(true)
$('openPair').onclick=()=>switchMode(true)
$('pairForm').onsubmit=async e=>{
  e.preventDefault()
  if(pod||opening)return
  const token=$('token').value
  $('token').value=''
  $('pair').disabled=true
  await check('pair',token)
  $('pair').disabled=false
}
$('cancel').onclick=()=>check('cancel')
$('chat').onsubmit=e=>{
  e.preventDefault()
  const msg=$('message').value.trim()
  if(!msg||busy||held||!online)return
  $('message').value=''
  ask(msg)
}
async function ask(body){
  closeImage()
  busy=true
  controls()
  clearTimeout(timer)
  window.speechSynthesis?.cancel()
  const voice=typeof body!=='string'
  line('Tu',voice?'Nota vocale':body)
  state('ELABORAZIONE','face=thinking','caption=','level=0')
  try{
    const result=pod?await pod.chat(body):alternate()?await api('cloud/chat',JSON.stringify({model:cloudModel,text:body})):await api(voice?'voice':'chat',body)
    if(!result.reply)throw Error(result.error||'Nessuna risposta')
    line('Muse',result.reply)
    if(result.imageId)await showImage(result.imageId).catch(()=>line('Sistema','Anteprima non disponibile. Apri Galleria nella console.'))
    const text=Array.from(result.reply.replace(/[\x00-\x1f]/g,' '))
    const caption=text.length>160?text.slice(0,159).join('')+'…':text.join('')
    state('RISPOSTA','face=speaking','caption='+caption)
    const local=window.speechSynthesis?.getVoices().find(v=>v.localService&&v.lang.startsWith('it'))
    if(sound&&local){
      const speech=new SpeechSynthesisUtterance(result.reply)
      speech.volume=volume/100
      speech.voice=local
      speechSynthesis.speak(speech)
    }
  }catch(e){
    line('Sistema',e.message)
    if(pod)await closePod(e.message)
    state('ERRORE','face=error','caption=Controlla la chat')
  }finally{
    busy=false
    controls()
    timer=setTimeout(()=>state('MUSE','face=idle','caption='),6500)
  }
}
async function micDown(){
  if(pod||alternate()||!online||busy||held)return
  const id=++serial
  held=true
  controls()
  clearTimeout(timer)
  window.speechSynthesis?.cancel()
  state('MICROFONO…','caption=')
  try{
    const stop=await record()
    if(!held||id!==serial){stop();return}
    capture=stop
    state('REGISTRAZIONE','face=listening','level=0.6')
    $('btnB').classList.add('pressed')
    timer=setTimeout(()=>micUp(true),30000)
  }catch{
    if(id===serial){
      micUp(false)
      line('Sistema','Microfono non disponibile. Consenti l’accesso oppure usa il testo.')
    }
  }
}
function micUp(submit){
  if(!held)return
  ++serial
  held=false
  clearTimeout(timer)
  $('btnB').classList.remove('pressed')
  const wav=capture?.()
  capture=null
  controls()
  if(submit&&wav)ask(wav)
  else{
    state('MUSE','face=idle','level=0')
    if(submit)line('Sistema','Tieni premuto finché appare REGISTRAZIONE e parla per almeno mezzo secondo.')
  }
}
window.addEventListener('pagehide',()=>{if(real)micUp(false)})


const hint=$('usbHint').textContent
async function closePod(note=hint){
  await pod?.close()
  pod=null
  $('plug').textContent='Usa TriviaPOD via USB'
  $('usbHint').textContent=note
  $('log').replaceChildren()
  await check()
}
$('plug').onclick=async()=>{
  if(pod)return closePod()
  const device=new Pod()
  opening=true
  controls()
  $('pair').disabled=true
  $('usbHint').textContent='Seleziona la porta del TriviaPOD…'
  try{
    await device.connect()
    pod=device
    $('log').replaceChildren()
    $('plug').textContent='Scollega USB'
    $('usbHint').textContent='Invio tramite il dispositivo fisico. Solo testo.'
    pod.port.addEventListener('disconnect',()=>{if(pod===device&&!busy)closePod('USB scollegata.')})
  }catch(e){
    await device.close()
    $('usbHint').textContent=e.name==='NotFoundError'?'Nessuna porta selezionata. Controlla il cavo dati.':e.message
  }finally{
    opening=false
    $('pair').disabled=false
    controls()
    await check()
  }
}
if(location.hash!=='#demo')switchMode(true)
render()
window.addEventListener('hashchange',()=>switchMode(location.hash!=='#demo'))
