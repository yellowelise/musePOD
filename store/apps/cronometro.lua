local ms,s,running=0,0,false
local function two(n) return n<10 and "0"..n or ""..n end
return function(e,t)
  if e==1 then
    if running then ms=ms+t-s else s=t end
    running=not running
  elseif e==2 then running=false ms=0 end
  if running then awake() end
  local x=(ms+(running and t-s or 0))//100
  return "Cronometro",two(x//600)..":"..two(x//10%60).."."..(x%10),running and "In corso" or ms>0 and "In pausa" or "Pronto",running and "Pausa" or ms>0 and "Riprendi" or "Avvia","Azzera",x%600//6
end
