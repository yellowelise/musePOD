const jq=window.jQuery
const normalize=value=>value.toLowerCase().normalize('NFD').replace(/\p{M}/gu,'').replace(/[-._/:]+/g,' ')
const modelId=item=>item.id?.split('~')[0]||''

function match({term=''},item){
  if(!term.trim())return item
  if(!item.id)return null
  const text=normalize(item.text+' '+modelId(item))
  return normalize(term).split(/\s+/).every(word=>text.includes(word))?item:null
}

function result(item){
  if(!item.id||!item.id.includes('/'))return item.text
  const line=document.createElement('div')
  const id=document.createElement('span')
  id.className='picker-id'
  id.textContent=modelId(item)
  line.append(item.text,id)
  return jq(line)
}

export function searchSelect(select,placeholder='Cerca per nome, categoria o ID'){
  if(!jq?.fn.select2)return
  const field=jq(select)
  field.select2({
    theme:'pod',width:'100%',minimumResultsForSearch:0,
    matcher:match,templateResult:result,
    language:{noResults:()=> 'Nessun risultato. Prova un altro termine.',searching:()=> 'Ricerca…'}
  })
  const box=field.next().find('[role=combobox]')
  const label=select.labels?.[0]?.firstChild?.textContent?.trim()
  if(label){
    const value=box.attr('aria-labelledby')
    box.attr('aria-label',label).removeAttr('aria-labelledby').attr('aria-describedby',value)
  }
  field.on('select2:open.picker',()=>{
    const search=document.querySelector('.select2-container--open .select2-search__field')
    if(!search)return
    search.placeholder=placeholder
    search.setAttribute('aria-label',placeholder)
    search.focus({preventScroll:true})
    // Select2 can suppress the first paste after Enter or Escape closed the last search.
    if(search.dataset.reopened)jq(search).trigger('input')
    search.dataset.reopened='1'
  })
}

export function clearPickers(parent){
  for(const select of parent.querySelectorAll('select.select2-hidden-accessible')){
    jq(select).off('.picker').select2('destroy')
  }
}

export function setSelection(select,value){
  select.value=value
  if(jq?.fn.select2)jq(select).trigger('change.select2')
}

// Select2 fires jQuery change events. Keep programmatic refreshes separate from user choices.
export function onSelection(select,fn){
  if(jq?.fn.select2)jq(select).on('change.picker',fn)
  else select.addEventListener('change',fn)
}
