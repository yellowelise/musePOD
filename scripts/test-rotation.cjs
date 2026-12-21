// Render live LVGL frames with synthetic messages only.
const {chromium}=require('../.tools/node_modules/playwright-core')
const assert=require('node:assert/strict')
;(async()=>{
  const browser=await chromium.launch({channel:'chrome'})
  try{
    const page=await browser.newPage({viewport:{width:1280,height:840}})
    const errors=[]
    page.on('pageerror',err=>errors.push(err.message))
    await page.goto('http://127.0.0.1:8765/#demo')
    const screen=page.locator('#screen')
    page.setDefaultTimeout(7500)
    const volume=async n=>page.waitForFunction(n=>Number(document.querySelector('#screen').dataset.volume)===n,n)
    await volume(60)
    const b=await screen.boundingBox()
    const move=(x,y,steps=1)=>page.mouse.move(b.x+x*b.width/466,b.y+y*b.height/466,{steps})
    const pause=ms=>page.waitForTimeout(ms)
    const snap=async name=>{
      if(process.env.DIAL_PREVIEW)await page.locator('#pod').screenshot({path:'.tools/'+name+'.png'})
    }
    const turn=async(start,delta,name)=>{
      const steps=Math.ceil(Math.abs(delta)/5)
      for(let i=0;i<=steps;i++){
        const angle=(start+delta*i/steps)*Math.PI/180
        await move(233+206*Math.cos(angle),233+206*Math.sin(angle))
        if(!i)await page.mouse.down()
      }
      await pause(250)
      if(name==='dial-volume')await volume(85)
      if(name)await snap(name)
      await page.mouse.up()
      await pause(250)
    }
    const swipe=async(x,y,end)=>{
      await move(x,y);await page.mouse.down()
      await move(end,y,18);await page.mouse.up()
      // The simulated LVGL clock advances by 40 ms per rendered frame.
      // Allow the tile animation to settle even when the host is busy.
      for(let i=0;i<15;i++)await page.waitForResponse(r=>r.url().endsWith('/frame')&&r.ok())
    }
    await turn(-45,90,'dial-volume')
    await volume(85)
    await turn(45,-90)
    await volume(60)
    await turn(150,180)
    await volume(100)
    await turn(330,-370)
    await volume(0)
    assert.equal(await page.locator('#sound').innerText(),'Audio muto')
    await turn(0,90)
    await volume(25)
    assert.equal(await page.locator('#sound').innerText(),'Audio attivo')
    console.log('Clockwise, counterclockwise, full turns, mute and unmute OK')
    await swipe(440,230,54)
    await snap('dial-apps')
    await swipe(440,230,54)
    await snap('dial-list')
    await turn(10,130,'dial-settings')
    const selected=()=>screen.evaluate(canvas=>{
      const pixels=canvas.getContext('2d').getImageData(0,0,466,466).data
      let n=0
      for(let i=0;i<pixels.length;i+=4)if(Math.abs(pixels[i]-102)<6&&pixels[i+1]>238&&Math.abs(pixels[i+2]-218)<6)n++
      return n
    })
    assert(await selected()>80,'Missing settings highlight')
    await turn(140,-95)
    assert(await selected()>80)
    await volume(25)
    await swipe(50,230,410)
    await swipe(50,230,410)
    for(const text of ['Primo','Secondo']){
      await page.fill('#reply',text)
      await page.keyboard.press('Tab')
      await page.keyboard.press('Space')
      await pause(1350)
    }
    await swipe(54,232,410)
    const row=n=>page.waitForFunction(n=>document.querySelector('#screen').dataset.reader==='pod 2 '+n,n)
    await row(1)
    await turn(0,-38,'dial-history')
    await row(2)
    await turn(-38,38)
    await row(1)
    await volume(25)
    assert.deepEqual(errors,[])
    console.log('Rim swipe, settings, older and newer messages OK')
    const phone=await browser.newPage({viewport:{width:390,height:844},hasTouch:true,isMobile:true})
    await phone.goto('http://127.0.0.1:8765/#demo')
    const touch=await phone.context().newCDPSession(phone)
    await phone.waitForSelector('#screen[data-volume="60"]')
    await phone.locator('#screen').scrollIntoViewIfNeeded()
    const box=await phone.locator('#screen').boundingBox()
    const send=(type,touchPoints)=>touch.send('Input.dispatchTouchEvent',{type,touchPoints})
    for(let i=0;i<=18;i++){
      const a=(-125+5*i)*Math.PI/180
      await send(i?'touchMove':'touchStart',[{
        x:box.x+(233+205*Math.cos(a))*box.width/466,
        y:box.y+(233+205*Math.sin(a))*box.height/466
      }])
    }
    await phone.waitForSelector('#screen[data-volume="85"]',{timeout:5000})
    await send('touchEnd',[])
    await phone.waitForTimeout(300)
    assert.equal(await phone.getAttribute('#screen','data-volume'),'85')
    console.log('Touch across 12 o’clock on a phone viewport OK')
  }finally{await browser.close()}
})()
