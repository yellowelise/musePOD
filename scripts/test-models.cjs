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
  let saved,probe,model='muse'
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
  await click('Galleria')
  await click('Apri')
  await p.waitForSelector('.answer img')
  await fits()
  assert.match(await p.locator('.answer a').getAttribute('download'),/\.png$/)
  assert.deepEqual(errors,[])
  console.log('Mobile model editor, effort, test results, image generation and gallery OK')
 }finally{await b.close()}
})()
