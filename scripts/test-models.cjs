const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const png=require('node:fs').readFileSync(path.join(__dirname,'brands/muse.png')).toString('base64')
;(async()=>{
 const b=await chromium.launch({channel:'chrome'})
 try{
  const p=await b.newPage({viewport:{width:390,height:844}})
  p.setDefaultTimeout(7500)
  const models=[{router:'test/one',id:'test/one',category:'Conversazione',name:'Demo',effort:'auto',kind:'text',enabled:1,prompt:'Demo'},
    {router:'test/image',id:'test/image',category:'Immagini',name:'Camera',kind:'image',enabled:1}]
  const errors=[]
  let saved,probe,model='muse',budget=0,deleted=false
  p.on('pageerror',err=>{errors.push(err.message);console.error(err.message)})
  await p.route('https://test.invalid/**',r=>{
    const f=new URL(r.request().url()).pathname
    if(!f.startsWith('/api/'))return r.fulfill({path:path.join('cloud/public',f==='/'?'index.html':f.slice(1)),headers:{'Content-Security-Policy':"default-src 'self'; img-src 'self' data:"}})
    const data=r.request().postDataJSON()
    let json={}
    switch(f.slice(5)){
      case 'me':json={models,admin:true,model,mac:'020102030405',source:'system'};break
      case 'admin':json={models,pods:[]};break
      case 'catalog':json={models:['one','two'].map(name=>({name,id:'test/'+name,input:1,output:2,efforts:name==='two'?['low']:[],format:'json_schema'}))};break
      case 'test':probe=data;json={task:'Demo',rows:[{ok:true,type:'text',sample:'Roma'},{type:'json_schema',valid:false,sample:'invalid'}]};break
      case 'model':saved=data;break
      case 'choose':model=data.model;break
      case 'usage':json={month:'2026-12',budget,spent:0.03,missing:0,rows:[{model,source:'system',total:0.03,calls:1}],jobs:[{model,ts:Date.now(),requestId:'recent',status:'done'}]};break
      case 'recover':assert.equal(data.requestId,'recent');json={reply:'Recupero riuscito'};break
      case 'budget':budget=data.budget;break
      case 'archives':json={chats:deleted?[]:[{model:'old/test',pairs:11,ts:Date.now()}]};break
      case 'history':assert.equal(data.all,true);json={messages:[{model:'demo/test',role:'assistant',text:'Storico di prova'}]};break
      case 'archive':assert.equal(data.model,'old/test');json={messages:[{role:'assistant',text:data.before?'Molto vecchio':'Archivio test'}],before:data.before?null:3};break
      case 'erase':assert.equal(data.model,'old/test');deleted=true;break
      case 'clear':assert.deepEqual(data,{model:'test/image'});break
      case 'chat':json={imageId:'1',reply:'Immagine salvata'};break
      case 'images':json={images:[{id:'1',ts:Date.now(),prompt:'Prova',model}]};break
      case 'image':json={data:png,mime:'image/png'};break
      default:errors.push(f)
    }
    return r.fulfill({json})
  })
  const click=name=>p.getByRole('button',{name,exact:true}).first().click()
  const fits=async()=>assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
  await p.goto('https://test.invalid/')
  await click('Modelli AI')
  await click('Modifica e prova')
  await p.waitForSelector('[name=id] + .select2')
  assert(!await p.isVisible('[name=effort]'))
  const search=async(name,term)=>{
    await p.click('[name='+name+'] + .select2 .select2-selection')
    const input=p.locator('.select2-search__field')
    await input.fill('nessunmodello999')
    await p.getByText('Nessun risultato.',{exact:false}).waitFor()
    await input.fill(term)
    await fits()
    await input.press('Enter')
  }
  await search('id','TWO test')
  assert.equal(await p.inputValue('[name=id]'),'test/two')
  await search('effort','low')
  await click('Prova testo e JSON')
  await p.getByText('JSON non conforme',{exact:false}).waitFor()
  await fits()
  assert(!saved)
  assert.equal(probe.effort,'low')
  await search('effort','auto')
  assert.equal(await p.locator('.checks').innerText(),'')
  await search('effort','low')
  await click('Salva categoria')
  await p.waitForSelector('[name=id]',{state:'detached'})
  assert.deepEqual(saved,probe)
  assert.equal(saved.previous,'test/one')
  await click('Il mio POD')
  await search('model','immagini')
  assert.equal(await p.inputValue('[name=model]'),'test/image')
  await click('Salva preferenza')
  await p.fill('[name=text]','Prova')
  await click('Genera e salva')
  await p.waitForSelector('.answer img')
  p.once('dialog',dialog=>dialog.accept())
  await click('Cancella la cronologia del modello')
  await p.waitForSelector('.answer img',{state:'detached'})
  await click('Galleria')
  await click('Apri')
  await p.waitForSelector('.answer img')
  await fits()
  assert.match(await p.locator('.answer a').getAttribute('download'),/\.png$/)
  await click('Consumi')
  await click('Recupera')
  await p.getByText('Recupero riuscito').waitFor()
  await p.fill('[name=budget]','2.50')
  await click('Salva soglia')
  await p.waitForFunction(()=>document.querySelector('[name=budget]')?.value==='2.5')
  assert.equal(budget,2.5)
  await click('Archivio')
  await click('Storico unico')
  await p.getByText('Storico di prova').waitFor()
  await p.getByText('demo/test',{exact:true}).waitFor()
  await click('Storico unico')
  await click('Apri / chiudi')
  await p.getByText('Archivio test').waitFor()
  await click('Precedenti')
  await p.getByText('Molto vecchio').waitFor()
  await fits()
  p.once('dialog',dialog=>dialog.accept())
  await click('Elimina chat')
  await p.getByText('Nessuna conversazione salvata.').waitFor()
  assert.deepEqual(errors,[])
  console.log('Mobile model editor, effort, test results, image generation and gallery OK')
 }finally{await b.close()}
})()
