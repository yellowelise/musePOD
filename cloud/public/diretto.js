const el=id=>document.getElementById(id)
let port,reader,writer,buffer='',pending=false,hasKey=false
function message(text,error=false){
  el('status').textContent=text
  el('status').dataset.error=String(error)
}
function controls(){
  el('connect').disabled=pending
  el('connect').textContent=port?'Disconnetti USB':'Collega il POD via USB'
  el('settings').disabled=pending||!port
  el('photo').disabled=pending||!port
  el('remove').disabled=!hasKey
}
async function close(){
  el('key').value=''
  await reader?.cancel().catch(()=>{})
  reader?.releaseLock()
  writer?.releaseLock()
  await port?.close().catch(()=>{})
  port=writer=reader=null
  hasKey=false
  buffer=''
}
async function request(command,timeout=24000){
  const photo=command==='pod.photo'?new Uint8Array(576*1024):null
  let length=0
  const bytes=new TextEncoder().encode('\n>'+command+'\n')
  const timer=setTimeout(()=>reader?.cancel().catch(()=>{}),timeout)
  try{
    await writer.write(bytes)
    const decoder=new TextDecoder()
    while(buffer.length<65536){
      const {done,value}=await reader.read()
      if(done)break
      buffer+=decoder.decode(value,{stream:true})
      const lines=buffer.split('\n')
      buffer=lines.pop()
      for(const line of lines){
        if(photo&&line.startsWith('@photo ')){
          const parts=line.trim().split(' ')
          if(parts.length!==3||Number(parts[1])!==length)throw Error()
          const chunk=Uint8Array.from(atob(parts[2]),char=>char.charCodeAt(0))
          photo.set(chunk,length)
          length+=chunk.length
          continue
        }
        if(!line.startsWith('@pod {'))continue
        const data=JSON.parse(line.slice(5))
        if(data.direct!==true)throw Error()
        hasKey=!!data.key
        if(photo&&data.ok){
          if(length<4||photo[0]!==255||photo[1]!==216||photo[length-2]!==255||photo[length-1]!==217)throw Error()
          data.jpeg=photo.subarray(0,length)
        }
        return data
      }
    }
    throw Error()
  }finally{clearTimeout(timer);bytes.fill(0)}
}
function action(id,fn){
  el(id).onclick=async()=>{
    if(pending)return
    pending=true
    controls()
    try{await fn()}
    catch{
      await close()
      message('Connessione interrotta. Verifica la porta USB e il firmware autonomo, poi riprova.',true)
    }finally{pending=false;controls()}
  }
}
function report(data,success){
  if(data.ok)return message(success)
  const error={
    0:'Controlla il Wi-Fi del POD e la connessione a Internet.',
    400:'Formato della chiave non valido.',
    401:'Chiave rifiutata da OpenRouter.',
    403:'Accesso negato da OpenRouter.',
    409:'POD occupato. Riprova tra poco.',
    429:'Limite raggiunto. Riprova più tardi.'
  }
  message(error[data.status]||'Operazione non confermata dal POD. Riprova.',true)
}
action('connect',async()=>{
  if(port){await close();return message('USB disconnessa. Puoi scollegare il cavo.')}
  if(!navigator.serial)return message('Apri questa pagina in Chrome o Edge su PC.',true)
  try{port=await navigator.serial.requestPort({filters:[{usbVendorId:0x303a,usbProductId:0x1001}]})}
  catch{return message('Nessuna porta selezionata.')}
  message('Verifica del firmware…')
  await port.open({baudRate:115200})
  reader=port.readable.getReader()
  writer=port.writable.getWriter()
  const data=await request('pod.direct',10000)
  if(!data.ok)throw Error()
  message('POD collegato · '+data.models+' modelli · '+(hasKey?'chiave salvata':'chiave assente'))
})
action('save',async()=>{
  const key=el('key').value.trim()
  el('key').value=''
  if(!/^sk-or-[a-zA-Z0-9_-]{20,220}$/.test(key))return message('Inserisci una chiave OpenRouter valida.',true)
  message('Il POD verifica la chiave con OpenRouter…')
  report(await request('pod.key='+key),'Chiave salvata. Tocca il logo sul POD e scegli il modello. Ora puoi disconnettere il cavo.')
})
action('test',async()=>{
  message('Verifica dal POD in corso…')
  const data=await request('pod.test')
  report(data,hasKey?'OpenRouter raggiungibile. Chiave verificata.':'OpenRouter raggiungibile. Inserisci una chiave.')
})
action('photo',async()=>{
  message('Trasferimento via USB… Lascia aperta la foto sul POD.')
  const result=await request('pod.photo',60000)
  if(result.status===404)return message('Apri una foto FLUX dalla cronologia del POD, poi riprova.',true)
  if(!result.jpeg)return report(result,'')
  const url=URL.createObjectURL(new Blob([result.jpeg],{type:'image/jpeg'}))
  const link=document.createElement('a')
  link.href=url
  link.download='musePOD-FLUX-'+Date.now()+'.jpg'
  link.click()
  setTimeout(()=>URL.revokeObjectURL(url),30000)
  message('JPEG ricevuto dal POD. Controlla i download del browser.')
})
action('remove',async()=>{
  if(!confirm('Rimuovere la chiave dal dispositivo e tornare a Muse?'))return
  el('key').value=''
  report(await request('pod.remove'),'Chiave rimossa. Muse è attivo.')
})
navigator.serial?.addEventListener('disconnect',async e=>{
  if(e.target!==port||pending)return
  await close()
  controls()
  message('POD disconnesso')
})
controls()
