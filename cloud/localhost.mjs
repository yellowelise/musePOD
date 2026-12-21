// Browser and simulator only. The physical POD goes directly to OpenRouter.
import http from 'node:http'
import {readFileSync} from 'node:fs'
import {join} from 'node:path'
import {createApp} from './server.mjs'

const dir=join(process.env.LOCALAPPDATA,'musePOD','localhost')
const read=name=>readFileSync(join(dir,name))
const cfg=JSON.parse(Buffer.from(read('config.secret').toString(),'base64url'))
if(cfg.origin!=='http://localhost:8766')throw Error('Usa la configurazione locale.')
const app=createApp(cfg,join(dir,'pod.sqlite'))
const reject=res=>{res.writeHead(403);res.end()}
const browser=http.createServer((req,res)=>{
  if(req.headers.host!=='localhost:8766')return reject(res)
  if(req.url==='/health')return res.end('{"ok":true,"local":true}')
  res.setHeader('X-Frame-Options','DENY')
  const type={'/diretto':'text/html','/diretto.js':'text/javascript','/diretto.css':'text/css'}[req.url]
  if(req.method==='GET' && type){
    res.setHeader('Cache-Control','no-store')
    res.setHeader('Content-Security-Policy',"default-src 'none'; script-src 'self'; style-src 'self'; frame-ancestors 'none'; form-action 'none'; base-uri 'none'")
    res.setHeader('Content-Type',type+'; charset=utf-8')
    res.setHeader('X-Content-Type-Options','nosniff')
    return res.end(readFileSync(new URL('./public'+req.url+(req.url==='/diretto'?'.html':''),import.meta.url)))
  }
  app.emit('request',req,res)
})
browser.listen(8766,'127.0.0.1',()=>console.log(cfg.origin))
