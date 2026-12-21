const levels=['none','minimal','low','medium','high','xhigh','max']

export function catalogEntries(rows,kind){
  const entries=[]
  for(const m of rows){
    if(!m.architecture?.input_modalities?.includes('text')||!m.architecture.output_modalities?.includes(kind)||
      !m.id.includes('/')||m.id.startsWith('openrouter/')||m.id.endsWith(':batch'))continue
    if(kind==='image'){
      const params=m.supported_parameters||{}
      if(params.input_references?.min>0||params.output_format?.values?.every(f=>!['png','jpeg','webp'].includes(f)))continue
      entries.push({kind,id:m.id,name:m.name,efforts:[]})
      continue
    }
    const input=Number(m.pricing?.prompt)*1e6,output=Number(m.pricing?.completion)*1e6
    if(!(input>=0&&output>=0))continue
    const params=m.supported_parameters||[],reason=m.reasoning
    const efforts=reason||params.includes('reasoning')||params.includes('reasoning_effort')
      ? levels.filter(e=>(e!=='none'||!reason?.mandatory)&&(!reason?.supported_efforts||reason.supported_efforts.includes(e))):[]
    const format=params.includes('structured_outputs')?'json_schema':params.includes('response_format')?'json_object':'prompt'
    entries.push({kind,id:m.id,name:m.name,input,output,efforts,format,audio:m.architecture.input_modalities.includes('audio'),defaultEffort:reason?.default_effort})
  }
  return entries
}

export function textRequest(model,messages){
  const body={model:model.router,messages,max_tokens:1200}
  if(model.effort!=='auto'){
    body.reasoning={effort:model.effort,exclude:true}
    body.provider={require_parameters:true}
  }
  return body
}

export function imageRequest(model,input){
  return {model:model.router,prompt:[model.prompt,input].filter(Boolean).join('\n'),response_format:'b64_json'}
}

export function raster(response){
  const data=response?.data?.[0]?.b64_json
  if(typeof data!=='string'||!data.length||data.length>8*1024*1024||/[^a-zA-Z0-9+/=]/.test(data))return
  const bytes=Buffer.from(data,'base64')
  if(bytes.length<32||bytes.toString('base64')!==data)return
  let mime
  if(bytes.subarray(0,8).toString('hex')==='89504e470d0a1a0a'&&bytes.toString('ascii',12,16)==='IHDR') {
    if(bytes.subarray(-8,-4).toString()!=='IEND')return
    mime='image/png'
  }else if(bytes.readUInt16BE()===0xffd8&&bytes.readUInt16BE(bytes.length-2)===0xffd9)mime='image/jpeg'
  else if(bytes.toString('ascii',0,4)==='RIFF'&&bytes.toString('ascii',8,12)==='WEBP'&&bytes.readUInt32LE(4)===bytes.length-8)mime='image/webp'
  if(mime)return {mime,data,bytes:bytes.length}
}

const samples=new Map([
  ['Conversazione',['Come si chiama la capitale italiana? Rispondi solo col nome.', 'Roma']],
  ['Sintesi',['Testo: "Dopo il confronto il gruppo ha rinviato il lancio da maggio a giugno." Riassumi indicando solo il mese definitivo.', 'giugno']],
  ['Programmazione',['In Python quale valore produce sum(i*i for i in range(4))? Solo il numero.', '14']],
  ['Analisi',['Uno sconto del 20% su 90 euro. Indica solo il nuovo prezzo intero senza unità.', '72']],
  ['Scrittura e lingue',['Traduci in inglese la parola italiana "luna". Una sola parola senza articolo.', 'moon']]
])
export async function probe(model,send){
  const [task,expected]=samples.get(model.category)||['Scrivi la sola parola oceano.', 'oceano']
  const rows=[]
  for(const type of model.kind==='image'?['image']:['text',model.format]){
    const started=Date.now(),row={type,ok:false}
    rows.push(row)
    try{
      const json=type!=='text'&&type!=='image'
      const input=task+(json?' Inserisci la risposta come stringa nel campo "risposta" di un oggetto JSON. Restituisci solo tale oggetto senza Markdown.':'')
      const body=type==='image'?imageRequest(model,'A single turquoise circle on a plain navy background, minimalist flat design.'):
        textRequest(model,[{role:'system',content:model.prompt||'Segui le istruzioni.'},{role:'user',content:input}])
      if(type==='json_schema')body.response_format={type,json_schema:{name:'prova',strict:true,schema:{
        type:'object',properties:{risposta:{type:'string'}},required:['risposta'],additionalProperties:false}}}
      if(type==='json_object')body.response_format={type}
      if(body.response_format&&json)body.provider={require_parameters:true}
      const result=await send(body)
      row.cost=result?.usage?.cost
      row.tokens=result?.usage?.total_tokens
      if(type==='image'){
        const image=raster(result)
        row.ok=!!image
        row.sample=image?image.mime+' · '+Math.ceil(image.bytes/1024)+' KB':'Immagine assente, non valida o troppo grande.'
      }else{
        const choice=result?.choices?.[0],value=choice?.message?.content
        let answer=typeof value==='string'?value.trim():''
        row.sample=answer.slice(0,180)||'Risposta vuota'
        if(json){
          let obj
          try{obj=JSON.parse(answer)}catch{}
          row.valid=!!obj&&typeof obj.risposta==='string'&&Object.keys(obj).length===1
          answer=row.valid?obj.risposta:''
        }
        row.ok=choice?.finish_reason!=='length'&&answer.trim().replace(/[.!]$/,'').toLowerCase()===expected.toLowerCase()
      }
    }catch(err){
      row.sample=[429,502].includes(err.status)?err.message:'Prova non riuscita.'
      if(err.stop||err.status===429)break
    }finally{row.ms=Date.now()-started}
  }
  return {rows,task:model.kind==='image'?'Generazione di un cerchio turchese su fondo blu.':task,expected:model.kind==='image'?null:expected}
}
