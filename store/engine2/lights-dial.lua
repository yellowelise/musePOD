return play(8,"Spegni le luci e le due vicine",function()
  lives=-1
  local lamps,n,moves={},0,0
  local function flip(k)
    for j=-1,1 do
      local i=(k-1+j)%n+1
      lamps[i]=not lamps[i]
    end
  end
  local function empty()
    for i=1,n do if lamps[i] then return false end end
    return true
  end
  local function stage()
    n=6+score moves=0 lamps={}
    for i=1,n do if rand(2)==0 then flip(i) end end
    if empty() then flip(1) end
  end
  stage()
  return function(tap,dt,x,y,a,r)
    if tap and r>22 then
      flip(near(a,n)) moves=moves+1 sound(4)
      if empty() then gain(cx,cy) stage() end
    end
    for i=1,n do
      local b=(i-1)*360/n
      arc(63,32,b,180/n-2,lamps[i] and gold or navy)
      bead(b,48,4,lamps[i] and snow or ink)
    end
    label(cx,cy,moves,3,snow)
    return "Ogni tocco cambia tre luci"
  end
end)
