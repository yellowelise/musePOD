const $=id=>document.getElementById(id)
const status=v=>$('usbStatus').textContent=v
let port,reader,writer,buffer=''
const enc=new TextEncoder()
async function close(){
  $('usbForm').hidden=true
  $('usbCode').value=''
  $('usbMac').textContent=''
  await reader?.cancel().catch(()=>{})
  reader?.releaseLock()
  writer?.releaseLock()
  await port?.close().catch(()=>{})
  port=reader=writer=null
  buffer=''
  $('usbRead').disabled=false
}
async function request(command,timeout){
  const dec=new TextDecoder()
  await writer.write(enc.encode('\n>'+command+'\n'))
  const timer=setTimeout(()=>reader?.cancel().catch(()=>{}),timeout)
  try{
    while(buffer.length<65536){
      const {done,value}=await reader.read()
      if(done)break
      buffer+=dec.decode(value,{stream:true})
      const lines=buffer.split('\n')
      buffer=lines.pop()
      for(const line of lines){
        if(!line.startsWith('@pod {'))continue
        return JSON.parse(line.slice(5))
      }
    }
    throw Error('Nessuna risposta dal firmware AI / 2FA.')
  }finally{clearTimeout(timer)}
}
$('usbRead').onclick=async()=>{
  if(!navigator.serial)return status('Apri questa pagina in Chrome o Edge su PC.')
  $('usbRead').disabled=true
  try{
    port=await navigator.serial.requestPort({filters:[{usbVendorId:0x303a,usbProductId:0x1001}]})
    await port.open({baudRate:115200})
    reader=port.readable.getReader()
    writer=port.writable.getWriter()
    const {mac}=await request('pod.mac',8000)
    if(!/^[A-F0-9]{12}$/.test(mac))throw Error('MAC non valido.')
    $('usbMac').textContent=mac.match(/../g).join(':')
    $('usbForm').hidden=false
    status('TriviaPOD connesso')
  }catch{await close();status('Controlla cavo, porta USB e versione del firmware.')}
}
$('usbForm').onsubmit=async e=>{
  e.preventDefault()
  const code=$('usbCode').value.trim()
  $('usbCode').value=''
  if(!/^[A-Za-z0-9_-]{24}$/.test(code))return status('Inserisci il codice di 24 caratteri ricevuto dal superadmin.')
  e.submitter.disabled=true
  status('Attendo la conferma del POD…')
  try{
    const reply=await request('pod.pair='+code,25000)
    status(reply.ok?'Associazione completata. Dopo la password, scorri a destra sul POD e tocca AI / 2FA.':'Controlla il Wi-Fi del POD e la validità del codice.')
  }catch{status('Verifica la connessione del POD.')}
  finally{await close();e.submitter.disabled=false}
}
$('usbClose').onclick=()=>$('usb').close()
$('usb').onclose=()=>{status('');close();if(location.hash==='#usb')history.replaceState(null,'','/')}
if(location.hash==='#usb')$('usb').showModal()
