return play(6,"Tocca le curve e collega i tubi",function()
  lives=-1
  local start,exit,inlet,bend,delay=0,0,{},{},0
  local function make()
    start=rand(8)
    exit=start
    for i=1,3 do
      inlet[i]=rand(8)
      bend[i]=(rand(2)==0 and -1 or 1)*(1+rand(2))
      exit=(exit+bend[i])%8
    end
  end
  make()
  return function(tap,dt,x,y,a,r)
    if t<delay then return "Flusso collegato!" end
    if tap then
      local k=r<30 and 1 or r<49 and 2 or 3
      inlet[k]=(inlet[k]+1)%8
      sound(k+1)
    end
    local endAt=start
    dot(cx,cy,9,ice)
    ray(start*45,8,12,4,ice)
    for i=1,3 do
      local rad=19*i+2
      rail(rad,1,navy)
      local b=inlet[i]*45
      local c=endAt==inlet[i] and ice or violet
      ray(b,rad-10,rad,4,c)
      arc(rad+2,5,b+bend[i]*22.5,abs(bend[i])*22.5,c)
      ray(b+bend[i]*45,rad,rad+9,4,c)
      bead(b,rad,3,snow)
      endAt=c==ice and (inlet[i]+bend[i])%8 or -1
    end
    bead(exit*45,69,4,gold)
    if endAt==exit and not over then gain(cx,cy) delay=t+500 make() end
    return "Collega il blu al punto oro"
  end
end)
