// Sample once per rendered frame, regardless of the pointer event rate.
export function tiltControl(pad,pod,label){
  const keys=new Set()
  const arrows=['ArrowUp','ArrowDown','ArrowLeft','ArrowRight']
  let pointer=null,current='',pending=''
  function move(x,y){
    const scale=Math.max(1,Math.hypot(x,y))
    x/=scale
    y/=scale
    const amount=Math.round(Math.hypot(x,y)*100)
    const active=amount>0
    pad.classList.toggle('active',active)
    pod.classList.toggle('tilting',active)
    pad.style.setProperty('--dx',x*60+'%')
    pad.style.setProperty('--dy',y*60+'%')
    pod.style.setProperty('--roll',x*12+'deg')
    pod.style.setProperty('--pitch',-y*12+'deg')
    label.textContent=active?Math.min(amount,100)+'%':'Inclina'
    // Keep a brief tap for one frame, but never queue a trail of old positions.
    current=active?'tilt='+Math.round(x*100)+','+Math.round(y*100):''
    if(current)pending=current
  }
  function drag(e){
    if(e.pointerId!==pointer)return
    const r=pad.getBoundingClientRect()
    const x=e.clientX-r.left-r.width/2,y=e.clientY-r.top-r.height/2
    // Ignore rounding and small tremors when grabbing the center.
    if(Math.hypot(x,y)<3)move(0,0)
    else move(x/(r.width*.34),y/(r.height*.34))
  }
  pad.onpointerdown=e=>{
    if(pointer!==null||e.button!==0)return
    keys.clear()
    pointer=e.pointerId
    pad.setPointerCapture(pointer)
    drag(e)
  }
  pad.onpointermove=drag
  pad.onpointerup=pad.onpointercancel=pad.onlostpointercapture=e=>{
    if(e.pointerId!==pointer)return
    pointer=null
    move(0,0)
    if(e.type!=='pointerup')pending=''
  }
  function steer(){
    move(keys.has('ArrowRight')-keys.has('ArrowLeft'),keys.has('ArrowDown')-keys.has('ArrowUp'))
  }
  window.addEventListener('keydown',e=>{
    if(pointer!==null||!arrows.includes(e.key)||e.altKey||e.ctrlKey||e.metaKey||
       document.querySelector('dialog[open]')||e.target.closest('input,select,textarea,[contenteditable],.select2-container'))return
    e.preventDefault()
    if(e.repeat)return
    keys.add(e.key)
    steer()
  })
  window.addEventListener('keyup',e=>{
    if(keys.delete(e.key))steer()
  })
  function reset(){
    if(pointer!==null&&pad.hasPointerCapture(pointer))pad.releasePointerCapture(pointer)
    pointer=null
    keys.clear()
    move(0,0)
    pending=''
  }
  window.addEventListener('blur',reset)
  document.addEventListener('visibilitychange',reset)
  return {reset,sample(){
    const value=current||pending
    pending=''
    return value
  }}
}
