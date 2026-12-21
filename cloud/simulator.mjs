// WSL's loopback is separate from Windows. Exchange one local simulator
// request via stdin/stdout without opening a network listener on the LAN.
import {readFileSync} from 'node:fs'
import {join} from 'node:path'
const {route,headers,body}=JSON.parse(readFileSync(0,'utf8'))
if(!['device','choose','chat','voice','recover','history','image'].includes(route))throw Error('Simulator only')
const cfg=JSON.parse(readFileSync(join(process.env.LOCALAPPDATA,'musePOD/localhost/device.secret')))
const bytes=Buffer.from(body,'base64')
const voice=route==='voice'
const h={'X-Pod':'1','Authorization':'Bearer '+cfg.token,'Content-Type':voice?'application/octet-stream':'application/json'}
if(voice)Object.assign(h,{'X-Pod-Model':headers['X-Pod-Model'],'X-Pod-Mac':cfg.mac,'X-Pod-Request':headers['X-Pod-Request']})
const response=await fetch('http://localhost:8766/api/'+route,{
  method:'POST',headers:h,redirect:'error',signal:AbortSignal.timeout(55000),
  body:voice?bytes:JSON.stringify({...JSON.parse(bytes.toString()),mac:cfg.mac})
})
const data=await response.json()
if(!response.ok)Object.assign(data,{mac:cfg.mac,pair:response.status===401,uncertain:response.status>=500})
process.stdout.write(JSON.stringify(data))
