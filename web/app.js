import {updateProfile,frameHeaders,rendered,previewMotion,museName} from './avatar.js'
import {closeHistory} from './history.js'
import {diagnostics} from './diagnostics.js'
import {tiltControl} from './tilt.js'
import {searchSelect,setSelection,onSelection} from './search/picker.js'
const $=id=>document.getElementById(id)
let classic=new URLSearchParams(location.search).get('classic')==='1'
const appButton=()=>classic?'Giochi e strumenti offline':'Store e Le mie app'
const canvas=$('screen'), ctx=canvas.getContext('2d',{alpha:false})
const tilt=tiltControl($('tiltPad'),$('pod'),$('tiltLabel'))
let queue=[], held=false, asleep=false, sound=true, volume=60, zoom=100, timer, mode='idle'
const send=(...commands)=>queue.push(...commands)
function state(label,...commands){
  $('state').textContent=label
  send(...commands)
}
function scene(name){
  tilt.reset()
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
  if(offlinePage)return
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
    showReply($('reply').value || '…')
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
  tilt.reset()
  $('sleep').textContent=asleep?'Riattiva':'Standby'
  state(asleep?'STANDBY':'ATTIVO','face=idle','asleep='+Number(asleep))
}
onkeydown=e=>{
  if(document.querySelector('dialog[open]')||e.target.closest('input,select,.select2-container')||e.repeat)return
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
let gameAudio
function gameNote(n){
  if(!sound||!gameAudio||gameAudio.state!=='running')return
  const osc=gameAudio.createOscillator(),gain=gameAudio.createGain(),now=gameAudio.currentTime
  osc.type='triangle'
  osc.frequency.value=[330,392,440,494,523,659,784,880][n-1]
  gain.gain.setValueAtTime(volume*.001,now)
  gain.gain.linearRampToValueAtTime(0,now+.08)
  osc.connect(gain).connect(gameAudio.destination)
  osc.start(now)
  osc.stop(now+.08)
}
canvas.onpointerdown=e=>{
  if(offlinePage && window.AudioContext && sound){
    gameAudio??=new AudioContext()
    if(gameAudio.state==='suspended')gameAudio.resume().catch(()=>{})
  }
  if(pointer!==null)return
  pointer=e.pointerId
  canvas.setPointerCapture(pointer)
  points=[point(e)]
  // A stationary finger produces no pointermove. Send its down event now
  // so the display can pause before the current page expires.
  if(!asleep&&((replying&&!offlinePage)||(!classic&&offlinePage===1)))streaming=true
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
  if(asleep){cancelStroke();return $('sleep').click()}
  points.push(point(e))
  if(!streaming&&new Set(points.map(String)).size<3){
    previewMotion('waking')
    send('tap='+point(e))
    points=[]
  }else flushStroke(true)
  streaming=false
}
function cancelStroke(){
  if(streaming)send('stroke=up')
  pointer=null
  streaming=false
  points=[]
}
canvas.onpointercancel=canvas.onlostpointercapture=e=>{
  if(pointer===e.pointerId)cancelStroke()
}
let wheelDistance=0,wheelFrame=0
canvas.addEventListener('wheel',e=>{
  if(classic||offlinePage!==1||asleep||pointer!==null||!e.deltaY||e.ctrlKey)return
  e.preventDefault()
  wheelDistance+=e.deltaY*(e.deltaMode===1?16:e.deltaMode===2?204:1)
  if(wheelFrame)return
  wheelFrame=requestAnimationFrame(()=>{
    wheelFrame=0
    const dy=Math.sign(wheelDistance)*Math.min(168,Math.max(18,Math.abs(wheelDistance)))
    wheelDistance=0
    if(!classic&&offlinePage===1&&!asleep&&pointer===null&&dy){
      // Start on the list margin so a small wheel delta can never tap an app.
      const path=Array.from({length:9},(_,i)=>[39,Math.round(230+dy*(.5-i/8))])
      send('stroke='+path.join(';')+';up')
    }
  })
},{passive:false})
window.addEventListener('blur',cancelStroke)
document.addEventListener('visibilitychange',()=>{if(document.hidden)cancelStroke()})
function showReply(text){
  state('RISPOSTA','face=idle','level=0','reply='+text.replace(/\r\n?/g,'\n').replace(/\x00/g,' '))
}
let lastFrame=0,offlinePage=0,replying=false
async function render(){
  const start=performance.now()
  // Keep the simulator view alive (90 s timeout) without streaming a blank display.
  if(!document.hidden&&(!asleep||queue.length||start-lastFrame>=60000)){
    try{
      const headers=frameHeaders(held,busy)
      if(classic)headers['X-Pod-Classic']='1'
      const sample=tilt.sample()
      if(sample&&!asleep)send(sample)
      if(streaming)flushStroke()
      headers['X-Muse-Chat']=!real?'demo':pod?'usb':alternate()?'ai-'+cloudModel:'live'
      const response=await fetch('/frame',{method:'POST',headers,body:JSON.stringify(queue.splice(0))})
      if(!response.ok)throw Error(response.status)
      ctx.putImageData(new ImageData(new Uint8ClampedArray(await response.arrayBuffer()),466,466),0,0)
      lastFrame=performance.now()
      const active=response.headers.get('X-Pod-Reply')==='1'
      if(replying&&!active&&$('state').textContent==='RISPOSTA'&&!queue.length)state(real?'MUSE':'PRONTO')
      replying=active
      const request=response.headers.get('X-Pod-Models')
      if(/^~note[1-8]$/.test(request))gameNote(Number(request.at(-1)))
      else if(request)dialModels(request)
      const page=Number(response.headers.get('X-Pod-Page'))
      if(page!==offlinePage){
        offlinePage=page
        canvas.dataset.page=String(page)
        $('arcade').textContent=page?'Torna al quadrante':appButton()
        if(page){closeImage();hideCode();if(real)micUp(false)}
        controls()
      }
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
let cloudModel='muse',cloudName='',cloudInfo,cloudBusy=false,changingModel=false,cloudTimer
let codeTimer,codeExpiry,codeEpoch=0
const alternate=()=>real&&!pod&&cloudModel!=='muse'
const audioEnabled=()=>!!cloudInfo?.models?.find(m=>m.id===cloudModel)?.audio
const canTalk=()=>!alternate()||audioEnabled()&&$('cloudMic').checked
const recoveryKey=()=>cloudInfo?.mac&&'musepod.pending.'+cloudInfo.mac+'.'+cloudModel
function pendingId(){
  try{return localStorage.getItem(recoveryKey())}catch{return null}
}
function remember(id){
  try{
    if(id)localStorage.setItem(recoveryKey(),id)
    else localStorage.removeItem(recoveryKey())
  }catch{}
}
$('cloudMic').onchange=controls
$('arcade').onclick=()=>{
  if(held||busy||opening||changingModel||asleep)return
  closeImage()
  hideCode()
  send(offlinePage?'arcade=close':'arcade=open')
}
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
  clearTimeout(codeExpiry)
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
  codeExpiry=setTimeout(hideCode,90000)
  async function poll(){
    const started=Date.now()
    const r=await api('cloud/otp').catch(()=>({error:'Servizio non disponibile.'}))
    if(epoch!==codeEpoch)return
    if(r.error){
      $('digits').textContent=''
      $('expiry').textContent=r.error
      return
    }
    if(r.otp){
      // The next poll can stall. Expire the displayed code independently.
      const remaining=started+r.otp.seconds*1000-Date.now()
      if(!(remaining>0))return hideCode()
      clearTimeout(codeExpiry)
      codeExpiry=setTimeout(hideCode,remaining)
      $('digits').textContent=r.otp.code
      $('expiry').textContent='Scade tra '+r.otp.seconds+' s · Non condividerlo'
    }else if($('digits').textContent||Date.now()>until)return hideCode()
    codeTimer=setTimeout(poll,1800)
  }
  poll()
}
async function loadCloud(confirmedModel){
  if(!real||pod||opening||busy||held||cloudBusy)return
  cloudBusy=true
  try{
    // A successful choice is authoritative even if the next refresh goes offline.
    const info=confirmedModel?{...cloudInfo,model:confirmedModel}:await api('cloud/info')
    if(!real||pod||opening||busy||held)return
    if(!info.mac&&!info.error)return
    if(info.mac)$('cloudMac').textContent='MAC  '+info.mac.match(/../g).join(':')
    $('claimPod').hidden=!(info.paired===false||info.pair)
    $('showCode').disabled=!$('claimPod').hidden
    if(info.error){$('cloudNote').textContent=info.error;return}
    if(!confirmedModel&&info.model!==cloudModel&&$('message').value.trim()&&cloudInfo){
      $('cloudNote').textContent='Modello cambiato altrove. Salva la bozza e aggiorna la pagina.'
      return
    }
    cloudInfo=info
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
      previous=''
      $('cloudMic').checked=false
      cloudModel=info.model
      cloudName=models.find(m=>m.id===cloudModel)?.name||''
      clearTimeout(timer)
      if(canvas.dataset.reader)send('reset')
      send('face=idle','level=0','caption=')
      online=false
      await check()
    }
    showCloudCost(info)
    return info
  }catch{$('cloudNote').textContent='Console non raggiungibile.'}
  finally{cloudBusy=false;controls()}
}
function showCloudCost(info){
    const active=info.models?.find(m=>m.id===cloudModel)
    const purpose=active?.kind==='image'?'immagini a pagamento · salvate in Galleria':'chat di testo'
    $('cloudNote').textContent=alternate()?(info.source==='none'?'Configura una chiave su Console POD.':'OpenRouter · '+purpose+' · chiave '+({system:'di sistema',user:'utente',pod:'del POD'}[info.source]||'')):''
    if(alternate()&&info.month)$('cloudNote').textContent+=' · $'+info.spent+' questo mese'+(info.budget?' su $'+info.budget:'')+(info.missing?' · costi parziali':'')
}
searchSelect($('provider'))
onSelection($('provider'),e=>chooseModel(e.target.value))
async function chooseModel(id){
  const provider=$('provider')
  if(held||busy||pod||opening||cloudBusy){setSelection(provider,cloudModel);return false}
  changingModel=cloudBusy=true
  controls()
  try{
    const result=await api('cloud/choose',JSON.stringify({model:id}))
    if(result.error||result.model!==id)throw Error(result.error||'Cambio modello non confermato.')
    provider.blur()
    cloudBusy=false
    await loadCloud(result.model)
    return cloudModel===id
  }catch(err){$('cloudNote').textContent=err.message}
  finally{changingModel=cloudBusy=false;setSelection(provider,cloudModel);controls()}
}
async function dialModels(request){
  if(!real||pod)return send('models=demo')
  if(request!=='?'){
    const allowed=request==='muse'||cloudInfo?.models?.some(m=>m.id===request)
    const ok=allowed&&await chooseModel(request)
    return send(ok?'models=saved':'models=error')
  }
  const info=await loadCloud()
  if(!info)return send('models=error')
  if(info.paired===false)return send('models=demo')
  const clean=(s,n)=>String(s||'').replace(/[|\x00-\x1f]/g,' ').slice(0,n)
  const rows=['models=muse|Muse|Predefinito']
  for(const m of info.models||[]){
    if(/^[a-zA-Z0-9._:/~+-]{1,223}$/.test(m.id)&&m.name)
      rows.push('models='+m.id+'|'+clean(m.name,100)+'|'+clean(m.category,70))
  }
  if(rows.length>512||new Blob([JSON.stringify(rows)]).size>60000)return send('models=error')
  send('models=list '+rows.length+' '+Number(!!info.source&&info.source!=='none'),...rows)
}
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
  const locked=opening||changingModel
  $('openHistory').disabled=held||locked
  $('provider').disabled=busy||held||locked||!!pod
  $('podProvider').hidden=!!pod
  $('talk').disabled=!!offlinePage||real&&(!online||busy||locked||!!pod||!canTalk())
  $('voiceRoute').hidden=!alternate()||!audioEnabled()
  $('voiceTarget').textContent='Invia la voce a '+cloudName+' via OpenRouter · a pagamento'
  $('cloudMic').disabled=busy||held||locked
  $('recover').hidden=!alternate()||!pendingId()
  $('recover').disabled=busy||held||locked
  $('voiceHelp').hidden=!!pod||alternate()
  $('plug').disabled=busy||held||locked
  $('real').disabled=$('demo').disabled=busy||held||locked||!!pod
  $('restart').disabled=!!pod||locked||busy||held
  $('sleep').disabled=real
  $('message').disabled=busy||held||locked
  $('chat').querySelector('button').disabled=busy||held||locked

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
  $('museApproval').hidden=!info.approval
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
  if(pod||opening||changingModel||((held||busy)&&real))return
  closeImage()
  closeHistory()
  hideCode()
  clearInterval(cloudTimer)
  clearInterval(polling)
  if(real&&!useMuse&&!$('cancel').hidden)api('cancel').catch(()=>{})
  real=useMuse
  $('museApproval').hidden=true
  $('cloudMic').checked=false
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
  return true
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
function confirmNewRequest(){
  return !alternate()||!pendingId()||confirm('Una richiesta è ancora da verificare. Inviare una nuova richiesta a pagamento? Per recuperare la precedente premi Annulla.')
}
$('chat').onsubmit=e=>{
  e.preventDefault()
  const msg=$('message').value.trim()
  if(!msg||busy||held||opening||changingModel||!online||!confirmNewRequest())return
  $('message').value=''
  ask(msg)
}
$('recover').onclick=()=>{if(!busy&&!held&&alternate()&&pendingId())ask(null)}
async function ask(body){
  closeImage()
  busy=true
  controls()
  clearTimeout(timer)
  window.speechSynthesis?.cancel()
  const recovering=body===null
  const voice=!recovering&&typeof body!=='string'
  line(recovering?'Sistema':'Tu',recovering?'Recupero in corso…':voice?'Nota vocale':body)
  state('ELABORAZIONE','face=thinking','caption=','level=0')
  try{
    let result
    if(alternate()){
      const requestId=recovering?pendingId():crypto.randomUUID()
      if(!recovering)remember(requestId)
      result=recovering?await api('cloud/recover',JSON.stringify({requestId})):
        voice?await api('cloud/voice',body.slice(44),{'X-Pod-Model':cloudModel,'X-Pod-Request':requestId}):
        await api('cloud/chat',JSON.stringify({model:cloudModel,text:body,requestId}))
      if(result.balance&&cloudInfo)showCloudCost(Object.assign(cloudInfo,result.balance))
      if(result.reply||result.status==='removed'||result.error&&!result.uncertain&&!recovering)remember(null)
      if(result.status==='pending')throw Error('Risposta ancora in corso. Riprova il recupero fra poco.')
      if(result.status==='unknown')throw Error('Esito incerto. Controlla Consumi e Galleria prima di reinviare.')
      if(result.status==='removed')throw Error('Risposta eliminata.')
    }else result=pod?await pod.chat(body):await api(voice?'voice':'chat',body)
    if(result.approval){
      const help=$('museApproval').textContent
      if(result.reply)line('Muse',result.reply)
      line('Sistema',help)
      showReply(help)
      return
    }
    if(!result.reply)throw Error(result.error||'Nessuna risposta')
    line('Muse',result.reply)
    if(result.imageId)await showImage(result.imageId).catch(()=>line('Sistema','Anteprima non disponibile. Apri Galleria nella console.'))
    showReply(result.reply)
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
    timer=setTimeout(()=>state('MUSE','face=idle','caption='),6500)
  }finally{
    busy=false
    controls()
  }
}
async function micDown(){
  if(pod||opening||changingModel||!canTalk()||!online||busy||held||!confirmNewRequest())return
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
function openMode(){
  const apps=location.hash==='#apps'||location.hash==='#arcade'
  classic=location.hash==='#arcade'||new URLSearchParams(location.search).get('classic')==='1'
  $('appHelp').hidden=classic
  $('arcade').textContent=appButton()
  const hash=location.hash
  if(switchMode(!apps&&hash!=='#demo')&&apps){
    history.replaceState(null,'',hash)
    send('arcade=open')
  }
}
if(location.hash!=='#demo')openMode()
diagnostics(()=>({frames:lastFrame>0&&performance.now()-lastFrame<(asleep?65000:5000),usb:!!pod}))
render()
window.addEventListener('hashchange',openMode)
