// Costs are reported by the provider after generation. Store millionths of a
// dollar, without retaining any prompts, credentials, audio or response copies.
export function ledger({db,run,one,all,check,now,open}){
  db.exec(`
    CREATE TABLE IF NOT EXISTS budgets(mac TEXT PRIMARY KEY REFERENCES pods(mac), micros INTEGER NOT NULL);
    CREATE TABLE IF NOT EXISTS charges(mac TEXT REFERENCES pods(mac),model TEXT,source TEXT,ts INTEGER,cost INTEGER);
    CREATE INDEX IF NOT EXISTS monthly ON charges(mac,ts);
    CREATE TABLE IF NOT EXISTS jobs(
      mac TEXT REFERENCES pods(mac), request TEXT, model TEXT, ts INTEGER, status TEXT,
      turn INTEGER REFERENCES turns(id) ON DELETE SET NULL,
      image TEXT REFERENCES images(id) ON DELETE SET NULL, PRIMARY KEY(mac,request));
    CREATE INDEX IF NOT EXISTS recent_jobs ON jobs(mac,ts);
    CREATE INDEX IF NOT EXISTS job_turn ON jobs(turn);
    UPDATE jobs SET status='unknown' WHERE status='pending';
    CREATE TABLE IF NOT EXISTS quotas(id TEXT PRIMARY KEY, count INTEGER, until INTEGER);
  `)
  const month=()=>new Date(now()).toISOString().slice(0,7)
  const start=()=>Date.parse(month()+'-01T00:00:00Z')
  const dollars=n=>n/1e6
  function balance(mac){
    const limit=one('SELECT micros FROM budgets WHERE mac=?',mac)?.micros||0
    const {spent,missing}=one('SELECT coalesce(sum(cost),0) spent,count(*)-count(cost) missing FROM charges WHERE mac=? AND ts>=?',mac,start())
    return {month:month(),budget:dollars(limit),spent:dollars(spent),missing}
  }
  function report(mac){
    const rows=all('SELECT model,source,count(*) calls,coalesce(sum(cost),0) total,count(*)-count(cost) missing FROM charges WHERE mac=? AND ts>=? GROUP BY model,source ORDER BY total DESC',mac,start())
    return {...balance(mac),rows:rows.map(r=>({...r,total:dollars(r.total)}))}
  }
  function budget(mac,value){
    check(typeof value==='number'&&Number.isFinite(value)&&value>=0&&value<=100000&&Number.isSafeInteger(Math.round(value*1e6))&&(value===0||value>=0.01))
    run('INSERT OR REPLACE INTO budgets VALUES(?,?)',mac,Math.round(value*1e6))
    return balance(mac)
  }
  function quota(key,max,ms=60000){
    const t=now()
    const {count}=one(`INSERT INTO quotas VALUES(?,1,?) ON CONFLICT(id) DO UPDATE SET
      count=CASE WHEN until<=? THEN 1 ELSE count+1 END,
      until=CASE WHEN until<=? THEN excluded.until ELSE until END RETURNING count`,key,t+ms,t,t)
    check(count<=max,429,'Limite raggiunto. Riprova più tardi.')
  }
  function authorize(mac,source,kind){
    const b=balance(mac)
    check(!b.budget||b.spent<b.budget,409,'Budget mensile raggiunto.')
    quota('chat'+mac,12)
    if(kind==='image')quota('image'+mac,3)
    if(source==='system'){quota('pool',60);quota('shared'+mac,100,86400000)}
  }
  function record(mac,model,source,result){
    const value=result?.usage?.cost
    const cost=typeof value==='number'&&value>=0&&Number.isSafeInteger(Math.round(value*1e6))?Math.round(value*1e6):null
    run('INSERT INTO charges VALUES(?,?,?,?,?)',mac,model,source,now(),cost)
  }
  function lookup(mac,request){
    const j=one('SELECT j.*,t.answer FROM jobs j LEFT JOIN turns t ON j.turn=t.id AND j.mac=t.mac AND j.model=t.model WHERE j.mac=? AND j.request=?',mac,request)
    if(!j)return null
    const reply=j.answer?open(mac+j.model,j.answer):undefined
    return {requestId:request,model:j.model,status:j.status==='done'&&!reply&&!j.image?'removed':j.status,reply,imageId:j.image||undefined}
  }
  function recent(mac){
    return all(`SELECT request AS requestId,model,ts,
      CASE WHEN status='done' AND turn IS NULL AND image IS NULL THEN 'removed' ELSE status END AS status
      FROM jobs WHERE mac=? ORDER BY ts DESC,rowid DESC LIMIT 20`,mac)
  }
  function begin(mac,request,model){
    run("INSERT INTO jobs(mac,request,model,ts,status) VALUES(?,?,?,?,'pending')",mac,request,model,now())
  }
  function finish(mac,request,turn,image){
    run("UPDATE jobs SET status='done',turn=?,image=? WHERE mac=? AND request=?",turn,image||null,mac,request)
  }
  function fail(mac,request){
    run("UPDATE jobs SET status='unknown' WHERE mac=? AND request=? AND status='pending'",mac,request)
  }
  return {balance,report,budget,authorize,record,lookup,recent,begin,finish,fail}
}

export function audioPrompt(pcm){
  const wav=Buffer.alloc(44)
  wav.write('RIFF')
  wav.writeUInt32LE(pcm.length+36,4)
  wav.write('WAVEfmt ',8)
  wav.writeUInt32LE(16,16)
  wav.writeUInt16LE(1,20)
  wav.writeUInt16LE(1,22)
  wav.writeUInt32LE(16000,24)
  wav.writeUInt32LE(32000,28)
  wav.writeUInt16LE(2,32)
  wav.writeUInt16LE(16,34)
  wav.write('data',36)
  wav.writeUInt32LE(pcm.length,40)
  return [{type:'text',text:'Rispondi alla domanda vocale nella lingua di chi parla.'},
          {type:'input_audio',input_audio:{format:'wav',data:Buffer.concat([wav,pcm]).toString('base64')}}]
}
