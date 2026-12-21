const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const p=await browser.newPage({viewport:{width:1280,height:840},hasTouch:true})
    p.setDefaultTimeout(7500)
    const errors=[]
    p.on('pageerror',e=>errors.push(e.message))
    await p.route('**/muse/**',route=>{errors.push('Online request in demo');return route.abort()})
    await p.goto('http://127.0.0.1:8765/?classic=1#demo')
    const screen=p.locator('#screen')
    const page=n=>p.waitForFunction(n=>Number(document.querySelector('#screen').dataset.page)===n,n)
    await p.waitForSelector('#screen[data-volume]')
    const pad=p.locator('#tiltPad')
    assert(await pad.isVisible())
    await p.focus('#battery')
    await p.keyboard.press('ArrowLeft')
    assert.equal(await p.inputValue('#battery'),'79')
    assert.equal(await p.textContent('#tiltLabel'),'Inclina')
    await p.click('[data-mode=offline]')
    await p.waitForTimeout(500)
    const tap=async(x,y)=>{
      const r=await screen.boundingBox()
      await p.mouse.click(r.x+x*r.width/466,r.y+y*r.height/466)
    }
    const snap=async name=>{
      if(process.env.POD_PREVIEW)await screen.screenshot({path:'.tools/'+name+'.png'})
    }
    // Read the rendered grid, solve it, and verify every move on the actual LVGL canvas.
    async function solveMaze(){
      const open=await screen.evaluate(canvas=>{
        const ctx=canvas.getContext('2d')
        return Array.from({length:81},(_,i)=>{
          const [red,green]=ctx.getImageData(121+28*(i%9),136+28*Math.floor(i/9),1,1).data
          return red<32||green>160
        })
      })
      const queue=[10],parent=new Map([[10,null]])
      for(const cell of queue){
        for(const next of [cell-1,cell+1,cell-9,cell+9]){
          if(!open[next]||parent.has(next))continue
          queue.push(next)
          parent.set(next,cell)
        }
      }
      assert(parent.has(70))
      const path=[]
      for(let pos=70;pos!==10;pos=parent.get(pos))path.unshift(pos)
      const marble=cell=>p.waitForFunction(cell=>{
        const ctx=document.querySelector('#screen').getContext('2d')
        const [r,g]=ctx.getImageData(121+28*(cell%9),136+28*Math.floor(cell/9),1,1).data
        return r<140&&g>200
      },cell)
      // The first corridor is always straight for at least two cells.
      const dx=path[0]===11?1:0,dy=1-dx
      const box=await pad.boundingBox()
      await p.mouse.move(box.x+box.width/2,box.y+box.height/2)
      await p.mouse.down()
      await p.mouse.move(box.x+box.width*(.5+dx*.42),box.y+box.height*(.5+dy*.42))
      await marble(path[1])
      assert.equal(await p.textContent('#tiltLabel'),'100%')
      await p.mouse.up()
      assert.equal(await p.textContent('#tiltLabel'),'Inclina')
      await p.waitForTimeout(240)
      const back=dx?'ArrowLeft':'ArrowUp'
      await p.keyboard.down(back)
      await marble(10)
      await p.keyboard.up(back)
      await p.setViewportSize({width:390,height:844})
      await p.waitForTimeout(250)
      const small=await pad.boundingBox()
      assert(small.y+small.height<844)
      await p.touchscreen.tap(small.x+small.width*(.5+dx*.35),small.y+small.height*(.5+dy*.35))
      await marble(path[0])
      await p.waitForTimeout(320)
      await marble(path[0])
      await p.setViewportSize({width:1280,height:840})
      for(const cell of path.slice(1)){
        await tap(121+28*(cell%9),136+28*Math.floor(cell/9))
        await marble(cell)
      }
    }
    const left=async()=>{
      const box=await screen.boundingBox()
      await p.mouse.move(box.x+box.width*.8,box.y+box.height*.5)
      await p.mouse.down()
      await p.mouse.move(box.x+box.width*.2,box.y+box.height*.5,{steps:18})
      await p.mouse.up()
      for(let i=0;i<15;i++)await p.waitForResponse(r=>r.url().endsWith('/frame')&&r.ok())
    }
    await left()
    await tap(233,181)
    await page(1)
    await snap('arcade')
    await tap(427,233)
    await p.waitForFunction(()=>document.querySelector('#screen').getContext('2d').getImageData(222,76,1,1).data[1]>220)
    await snap('arcade-classics')
    for(let i=0;i<6;i++){
      await tap(i%2?313:153,135+Math.floor(i/2)*83)
      await page(i+2)
      if(i===1){
        const flash=()=>p.waitForFunction(()=>{
          const ctx=document.querySelector('#screen').getContext('2d')
          for(let pad=0;pad<4;pad++){
            const x=233+(pad%2?90:-90),y=241+(pad<2?-35:35)
            if(ctx.getImageData(x,y,1,1).data.slice(0,3).every(c=>c>245))return pad+1
          }
        }).then(h=>h.jsonValue())
        const pad=await flash()-1
        await p.waitForTimeout(900)
        await snap('game-1')
        await tap(233,241) // Neutral hub
        await tap(110,119) // Outside the wheel
        await tap(pad%2?292:174,pad<2?182:300)
        await p.waitForTimeout(330)
        assert.equal(await flash(),pad+1) // Next round repeats the first pad.
      }else if(i!==2)await tap(...[[146,154],null,null,[118,155],[146,154],[233,233]][i])
      await p.waitForTimeout(230)
      if(i!==1)await snap('game-'+i)
      if(i===2)await solveMaze()
      if(i===5){
        const signal=(low,high)=>p.waitForFunction(([low,high])=>{
          const g=document.querySelector('#screen').getContext('2d').getImageData(331,241,1,1).data[1]
          return g>=low&&g<=high
        },[low,high])
        await signal(90,115)
        await tap(233,233) // Restart after a false start.
        await signal(220,255)
        await tap(233,233)
        await p.waitForTimeout(300)
        await tap(233,233) // A completed round can restart with the center button.
        await signal(170,190)
        await snap('game-5')
      }
      await tap(297,408)
      await p.waitForTimeout(200)
      await tap(169,408)
      await page(1)
    }
    await tap(233,369)
    await page(8)
    for(let i=0;i<4;i++){
      await tap(i%2?313:153,i<2?172:255)
      await page(9+i)
      if(i<2){
        await tap(233,322)
        await p.waitForTimeout(400)
        await tap(233,322)
      }
      if(i===2){
        await tap(308,288)
        await p.waitForSelector('#screen[data-volume="65"]')
      }
      await tap(169,408)
      await page(8)
    }
    await p.click('#arcade')
    await page(0)
    // The shortcut must work from settings without pressing an unrelated option.
    await left()
    await left()
    await p.click('#arcade')
    await page(1)
    await p.click('#pwr')
    await page(0)
    assert(await pad.isVisible())
    await p.goto('about:blank')
    await p.goto('http://127.0.0.1:8765/#arcade')
    await page(1)
    assert.deepEqual(errors,[])
    console.log('Six offline games, tilt pad, keyboard, touch, tools, volume, reset, exit and standby OK')
  }finally{await browser.close()}
})()
