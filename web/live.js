export async function api(action,body='',headers={},signal){
  const r=await fetch('/muse/'+action,{method:'POST',body,headers,signal})
  if(!r.ok)throw Error('Servizio locale non disponibile')
  return r.json()
}

// Capture mono PCM directly. Muse accepts WAV notes up to 2 MiB.
export async function record(){
  const stream=await navigator.mediaDevices.getUserMedia({audio:true})
  let audio
  try{
    audio=new AudioContext({sampleRate:16000})
    const source=audio.createMediaStreamSource(stream)
    const input=audio.createScriptProcessor(2048,1,1)
    const bytes=new ArrayBuffer(44+30*32000), data=new DataView(bytes)
    let pos=44
    input.onaudioprocess=e=>{
      for(const sample of e.inputBuffer.getChannelData(0)){
        if(pos>=bytes.byteLength)break
        data.setInt16(pos,Math.max(-1,Math.min(1,sample))*32767,true)
        pos+=2
      }
    }
    source.connect(input)
    input.connect(audio.destination)
    await audio.resume()
    return ()=>{
      stream.getTracks().forEach(t=>t.stop())
      input.disconnect()
      audio.close()
      if(pos<8044)return null
      const tag=(i,s)=>new Uint8Array(bytes,i,s.length).set(new TextEncoder().encode(s))
      const u32=(i,n)=>data.setUint32(i,n,true)
      tag(0,'RIFF');u32(4,pos-8);tag(8,'WAVEfmt ');u32(16,16)
      u32(20,65537);u32(24,16000);u32(28,32000);u32(32,1048578)
      tag(36,'data');u32(40,pos-44)
      return new Blob([bytes.slice(0,pos)],{type:'audio/wav'})
    }
  }catch(e){
    stream.getTracks().forEach(t=>t.stop())
    audio?.close()
    throw e
  }
}
