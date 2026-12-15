import {api} from './live.js'
import {museName} from './avatar.js'

const $=id=>document.getElementById(id)
const dialog=$('historyDialog'),scroll=$('historyScroll'),rows=$('historyRows')
const search=$('historySearch'),status=$('historyStatus'),older=$('older')
const day=new Intl.DateTimeFormat('it-IT',{dateStyle:'long'})
const clock=new Intl.DateTimeFormat('it-IT',{hour:'2-digit',minute:'2-digit'})
let chat='pod',messages=[],before=null,request=0,loading=false

function node(tag,text){
  const el=document.createElement(tag)
  el.textContent=text
  return el
}

function render(){
  const query=search.value.trim().toLocaleLowerCase('it')
  const fragment=document.createDocumentFragment()
  let date='',count=0
  for(const entry of messages){
    if(query&&!entry.text.toLocaleLowerCase('it').includes(query))continue
    const when=entry.at?day.format(entry.at):''
    if(when&&when!==date)fragment.append(node('h3',when))
    date=when
    const row=document.createElement('article')
    row.className=entry.role
    row.append(node('strong',entry.role==='user'?'Tu':dialog.dataset.ai||museName()))
    if(entry.at){
      const time=node('time',clock.format(entry.at))
      time.dateTime=new Date(entry.at).toISOString()
      row.append(time)
    }
    row.append(node('p',entry.text))
    fragment.append(row)
    count++
  }
  rows.replaceChildren(fragment)
  older.hidden=!before
  $('latest').disabled=!count
  if(loading)return
  if(query)status.textContent=count===1?'1 risultato':count+' risultati su '+messages.length+' messaggi'
  else if(!count)status.textContent=before?'Nessun messaggio visibile in questa pagina.':'Nessun messaggio in questa chat.'
  else status.textContent=count===1?'1 messaggio':count+' messaggi'
}

async function load(previous=false){
  const ticket=++request
  loading=true
  older.disabled=$('refreshHistory').disabled=true
  status.textContent='Caricamento messaggi…'
  try{
    const result=dialog.dataset.ai?await api('cloud/history'):await api('history',JSON.stringify({chat,before:previous?before:null}))
    if(ticket!==request||!dialog.open)return
    if(!Array.isArray(result.messages))throw Error(result.error||'Cronologia non disponibile.')
    const anchor=scroll.scrollHeight-scroll.scrollTop
    const known=new Set(previous?messages.map(m=>m.seq):[])
    const page=result.messages.filter(m=>!known.has(m.seq))
    messages=previous?[...page,...messages]:page
    before=result.before
    loading=false
    render()
    scroll.scrollTop=previous?scroll.scrollHeight-anchor:scroll.scrollHeight
  }catch(error){
    if(ticket===request)status.textContent=error.message
  }finally{
    if(ticket===request){
      loading=false
      older.disabled=$('refreshHistory').disabled=false
    }
  }
}

function clear(){
  request++
  messages=[]
  before=null
  search.value=''
  rows.replaceChildren()
  older.hidden=true
  status.textContent=''
  $('latest').disabled=true
}

function select(which){
  clear()
  chat=which
  $('podHistory').setAttribute('aria-pressed',chat==='pod')
  $('mainHistory').setAttribute('aria-pressed',chat==='main')
  load()
}

export function closeHistory(){
  if(dialog.open)dialog.close()
}
dialog.onclose=clear
$('openHistory').onclick=()=>{
  $('podHistory').parentElement.hidden=!!dialog.dataset.ai
  $('historyTitle').textContent=dialog.dataset.ai||'Cronologia'
  dialog.showModal();select('pod')
}
$('closeHistory').onclick=closeHistory
$('podHistory').onclick=()=>select('pod')
$('mainHistory').onclick=()=>select('main')
$('refreshHistory').onclick=()=>load()
older.onclick=()=>load(true)
search.oninput=()=>{render();scroll.scrollTop=0}
$('latest').onclick=()=>{search.value='';render();scroll.scrollTop=scroll.scrollHeight}
