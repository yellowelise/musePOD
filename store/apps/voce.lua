local names={"Originale","Calda","Profonda","Chiara","Acuta"}
local i=tone()
local msg="Timbro di Muse Live"
return function(e,t)
  if e==6 or e==7 then i=(i+(e==6 and 4 or 1))%5 msg="Timbro di Muse Live" end
  if e==1 then msg=preview(i) and "Anteprima" or "Verifica volume e audio" end
  if e==2 then msg=tone(i)==i and "Timbro salvato" or "Riprova" end
  if e==8 then msg=channel() end
  return "Voce",names[i+1],msg,"Ascolta",tone()==i and "In uso" or "Salva",i*25
end
