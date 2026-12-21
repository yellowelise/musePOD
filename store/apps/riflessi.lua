-- rand() accepts at most 512 choices, so compose the original 3700 ms range.
local function start(t) return t+1300+rand(370)*10+rand(10) end
local due,go,result=start(0)
return game(function(tap,t,x,y,dt,a,r)
  if tap and r<=62 then
    if result then due=start(t) go=nil result=nil
    else result=go and "Tempo  /  "..(t-go).." ms" or "Troppo presto!" end
  end
  if t>=due and not result and not go then go=t end
  local c=go and mint or result and red or 0xffb478
  dot(117,120,61,c)
  dot(117,120,58,ink)
  for i=0,7 do point(i*45,60,3,ink) end
  dot(117,120,51,c)
  dot(117,120,47,0x17223f)
  if result then
    if go then
      line(101,120,112,131,7,c)
      line(112,131,133,109,7,c)
    else
      for i=-1,1,2 do line(105,120+i*12,129,120-i*12,7,c) end
    end
  else
    bolt(117,120,2,c)
  end
  return result or (go and "Ora!" or "Aspetta il verde"),result and "Riprova" or ""
end)
