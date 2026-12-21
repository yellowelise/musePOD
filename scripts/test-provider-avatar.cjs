// Real renderer and paired Muse profile, simulated provider calls.
// No provider preferences are written and no avatar or chat data are saved.
const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const p=await browser.newPage()
    const models=['one','two'].map(id=>({id:'test/'+id,name:id,category:'Demo'}))
    const answer='Risposta di prova\n'+Array.from({length:12},(_,i)=>'Questa è la riga '+(i+2)).join('\n')
    let model='muse'
    const errors=[]
    p.on('pageerror',e=>errors.push(e.name))
    await p.route('**/muse/chat',route=>{errors.push('unexpected Muse request');return route.abort()})
    await p.route('**/muse/cloud/**',async route=>{
      const action=route.request().url().split('/').pop()
      if(action==='info')return route.fulfill({json:{mac:'020000000009',models,model,source:'system'}})
      const data=route.request().postDataJSON()
      if(action==='choose'){
        model=data.model
        return route.fulfill({json:{model}})
      }
      if(action==='chat'){
        assert.match(data.requestId,/^[0-9a-f-]{36}$/)
        assert.deepEqual(data,{model,text:'Prova',requestId:data.requestId})
        await p.waitForTimeout(1000)
        return route.fulfill({json:{reply:answer}})
      }
      errors.push(action)
      return route.abort()
    })
    const frame=async(chat,kind)=>p.waitForResponse(r=>r.url().endsWith('/frame')&&
      r.request().headers()['x-muse-chat']===chat&&r.headers()['x-muse-motion']===kind,{timeout:10000})
    const loaded=()=>p.waitForFunction(()=>document.querySelector('#preview').options.length>=8&&
      document.querySelector('#avatarNote').textContent.includes('sincronizzate'),null,{timeout:45000})
    await p.goto('http://127.0.0.1:8765/#muse')
    await loaded()
    await p.click('#motionOptions summary')
    await p.uncheck('#animate')
    const initial=(await frame('live','still')).request().headers()
    assert.equal(initial['x-muse-avatar'],'personal')
    const pixels=()=>p.evaluate(()=>{
      const data=document.querySelector('#screen').getContext('2d').getImageData(150,150,166,166).data
      return data.reduce((s,n)=>(s*31+n)|0,0)
    })
    await p.waitForTimeout(300)
    const portrait=await pixels()
    for(const choice of models){
      await p.selectOption('#provider',choice.id)
      await p.waitForFunction(name=>document.querySelector('#connection').textContent==='OpenRouter · '+name,choice.name)
      await p.waitForTimeout(2700)
      const h=(await frame('ai-'+choice.id,'still')).request().headers()
      for(const field of ['avatar','generation','size','theme'])assert.equal(h['x-muse-'+field],initial['x-muse-'+field],field)
      assert(await p.isVisible('#portrait'))
      assert.equal(await pixels(),portrait)
    }
    await p.check('#animate')
    await loaded()
    await p.fill('#message','Prova')
    const working=frame('ai-test/two','working')
    const shown=p.waitForResponse(r=>r.url().endsWith('/frame')&&
      r.request().postDataJSON().includes('reply='+answer)&&r.headers()['x-pod-reply']==='1',{timeout:10000})
    await p.press('#message','Enter')
    await working
    await p.getByText('Risposta di prova').waitFor()
    await shown
    const reply=await frame('ai-test/two','idle')
    assert.equal(reply.request().headers()['x-muse-avatar'],'personal')
    assert.equal(reply.headers()['x-pod-reply'],'1')
    await p.reload()
    await loaded()
    await frame('ai-test/two','idle')
    await p.selectOption('#provider','muse')
    assert.equal((await frame('live','idle')).request().headers()['x-muse-avatar'],'personal')
    assert.deepEqual(errors,[])
    console.log('Same portrait on two model switches, working animation, reply, reload and return to Muse OK')
  }finally{await browser.close()}
})()
