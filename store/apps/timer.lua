local target,elapsed,start,running=60,0,0,false
local function two(n) return n<10 and "0"..n or ""..n end
return function(e,t)
  if e==1 then
    if running then elapsed=elapsed+t-start else
      if elapsed>=target*1000 then elapsed=0 end
      start=t
    end
    running=not running
  elseif e==2 then running=false elapsed=0
  elseif not running and (e==6 or e==7) then
    local s=target+(e==6 and -10 or 10)
    if s>=10 and s<=5990 then target=s elapsed=0 end
  end
  local ms=elapsed+(running and t-start or 0)
  if ms>=target*1000 and running then running=false elapsed=target*1000 chirp() end
  local s=(target*1000-ms)//100
  if s<0 then s=0 end
  if running then awake() end
  return "Timer",two(s//600)..":"..two(s//10%60).."."..s%10,
    running and "In corso" or elapsed==target*1000 and "Tempo scaduto!" or elapsed>0 and "In pausa" or "Frecce per +/- 10 s",
    running and "Pausa" or elapsed==target*1000 and "Ripeti" or elapsed>0 and "Riprendi" or "Avvia","Azzera",ms//(target*10)
end
