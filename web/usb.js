// Web Serial client for SDK esp32/tools/muse/chat.py's console protocol.
// Only the two fixed commands below are sent. Never log the console.
const enc=new TextEncoder()
export class Pod {
  async connect(){
    if(!navigator.serial)throw Error('Apri questa pagina in Chrome o Edge per usare USB.')
    this.port=await navigator.serial.requestPort({filters:[{usbVendorId:0x303a,usbProductId:0x1001}]})
    await this.port.open({baudRate:115200})
    this.reader=this.port.readable.getReader()
    this.writer=this.port.writable.getWriter()
    this.buffer=''
    this.dec=new TextDecoder()
    await this.writer.write(enc.encode('\n>status\n'))
    const status=await this.read('@status',8000)
    if(status.board!=='M5Stack TriviaPOD'||status.chat!==true)throw Error('Serve un TriviaPOD con firmware Muse e chat USB.')
  }
  async close(){
    await this.reader?.cancel().catch(()=>{})
    this.reader?.releaseLock()
    this.writer?.releaseLock()
    await this.port?.close().catch(()=>{})
  }
  async read(prefix,ms){
    const until=Date.now()+ms
    while(Date.now()<until){
      const end=this.buffer.indexOf('\n')
      if(end>=0){
        const line=this.buffer.slice(0,end)
        this.buffer=this.buffer.slice(end+1)
        const i=line.indexOf(prefix+' {')
        if(i<0)continue
        const msg=JSON.parse(line.slice(i+prefix.length+1))
        if(msg.type==='error')throw Error('Il TriviaPOD segnala un errore. Verifica abbinamento e Wi-Fi sul dispositivo.')
        return msg
      }
      let timer
      try{
        const {value,done}=await Promise.race([this.reader.read(),new Promise((_,fail)=>{
          timer=setTimeout(()=>fail(Error('Il TriviaPOD non risponde. Controlla il firmware e la connessione USB.')),until-Date.now())
        })])
        if(done)throw Error('USB scollegata.')
        this.buffer+=this.dec.decode(value,{stream:true})
        if(this.buffer.length>100000)throw Error('Risposta USB non valida.')
      }finally{clearTimeout(timer)}
    }
    throw Error('Tempo di attesa USB scaduto.')
  }
  async chat(text){
    const data=enc.encode(text.replaceAll('\0',''))
    if(!data.length)throw Error('Scrivi un messaggio.')
    for(let i=0;i<data.length;i+=480){
      const bytes=[...enc.encode(i+480<data.length?'>chat+=':'>chat=')]
      for(const b of data.slice(i,i+480)){
        const escape={92:92,10:110,13:114,9:116}[b]
        if(escape)bytes.push(92,escape)
        else bytes.push(b)
      }
      await this.writer.write(Uint8Array.from([...bytes,10]))
      const ack=await this.read('@chat',5000)
      if(ack.type!=='ack'||ack.bytes!==Math.min(i+480,data.length))throw Error('Ricezione USB non confermata.')
    }
    const parts=new Map(),end=Date.now()+960000
    while(true){
      const f=await this.read('@chat',Math.min(100000,end-Date.now()))
      if(f.type==='done'){
        const reply=[...parts].sort(([a],[b])=>a-b).map(([,p])=>p.final||p.text).join('\n\n')
        if(!f.complete)throw Error('Risposta interrotta. Verifica la chat in Muse.')
        return {reply}
      }
      if(f.type==='text'||f.type==='final'){
        const item=parts.get(f.msg)||{text:'',final:''}
        item[f.type]+=f.text
        parts.set(f.msg,item)
      }
    }
  }
}
