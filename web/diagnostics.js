import {api} from './live.js'

const $=id=>document.getElementById(id)
const bench=[
  'Avvio senza account e apertura giochi dal logo',
  'Abbinamento e successiva riconnessione Wi-Fi',
  'Perdita di rete e recupero di una richiesta già inviata',
  'Disconnessione e riconnessione del cavo USB',
  'Movimento sui due assi del labirinto con IMU',
  'Timer, audio, standby e risveglio a batteria',
  'Canale vocale selezionato e microfono disattivato nei giochi',
  'Cambio account senza chat o note del proprietario precedente',
  'Ritorno alla build precedente su scheda di prova'
]

export function diagnostics(snapshot){
  const dialog=$('healthDialog'),list=$('checks')
  for(const name of bench){
    const l=document.createElement('label'),item=document.createElement('input')
    item.type='checkbox'
    l.append(item,name)
    $('bench').append(l)
  }
  let report
  async function check(){
    $('healthSave').disabled=$('healthRefresh').disabled=true
    list.textContent='Verifica in corso…'
    const probe=action=>api(action,'',{},AbortSignal.timeout(10000)).catch(()=>null)
    const [host,cloud,ports]=await Promise.all([
      probe('diagnostics'),probe('cloud/info'),
      navigator.serial?.getPorts().catch(()=>[])||[]
    ])
    const {frames,usb}=snapshot()
    list.replaceChildren()
    const rows=[]
    function add(test,ok,description){
      const el=document.createElement('div'),title=document.createElement('strong'),p=document.createElement('small')
      title.textContent=test+' · '+(ok?'OK':'Verifica')
      if(!ok)el.className='warn'
      p.textContent=description
      el.append(title,p)
      list.append(el)
      rows.push({test,ok,description})
    }
    const radio=host?.ble==='bluez'||host?.ble==='windows'
    const port=ports.some(p=>{const i=p.getInfo();return i.usbVendorId===0x303a&&i.usbProductId===0x1001})
    add('Server locale',!!host,host?.wsl?'Debian in WSL':host?'Linux attivo':'Riavvia il server locale e verifica WSL.')
    add('Simulatore',!!host?.renderer&&frames,frames?'Il display riceve fotogrammi.':'Controlla la build con bash scripts/simulator.sh.')
    add('Bluetooth',radio,host?.ble==='bluez'?'BlueZ disponibile.':radio?'Bridge Windows installato. La radio si verifica durante l’abbinamento.':'Prepara .tools/ble o verifica BlueZ.')
    add('Muse',host?.muse==='online',host?.muse==='online'?'Sessione attiva.':'Verifica l’abbinamento in Il mio Muse.')
    add('USB',usb||port,usb?'Sessione aperta.':port?'Porta compatibile autorizzata.':navigator.serial?'Porta non autorizzata o assente. Controlla il cavo dati.':'Web Serial non disponibile.')
    const paired=!!cloud?.mac&&!cloud.error&&cloud.paired!==false
    add('Console',paired,paired?'Dispositivo associato.':cloud?.paired===false?'POD locale da associare.':cloud?.pair?'Ripeti l’associazione.':'Controlla la connessione del backend.')
    report={created:new Date().toISOString(),checks:rows}
    $('healthSave').disabled=$('healthRefresh').disabled=false
  }
  $('health').onclick=()=>{dialog.showModal();check()}
  $('healthClose').onclick=()=>dialog.close()
  $('healthRefresh').onclick=check
  $('healthSave').onclick=()=>{
    const hardware=Array.from($('bench').querySelectorAll('input'),(el,i)=>({test:bench[i],verified:el.checked}))
    const a=document.createElement('a')
    a.download='musepod-diagnostica.json'
    a.href=URL.createObjectURL(new Blob([JSON.stringify({...report,hardware},null,2)],{type:'application/json'}))
    a.click()
    setTimeout(()=>URL.revokeObjectURL(a.href),1000)
  }
}
