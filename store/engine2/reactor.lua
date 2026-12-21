return play(0,"Tocca il nucleo e potenzialo",function()
  lives=-1
  local energy,level,auto,last=slot(2),slot(3),slot(4),0
  score=slot(5)
  return function(tap,dt,x,y,a,r)
    local cost=10+level*level*3
    local price=20+auto*auto*4
    local add=0
    if t-last>=1000 then last=t add=auto end
    if tap then
      if y<145 then add=add+level+1 sound(4) burst(x,y,ice)
      elseif x<cx and energy>=cost and level<99 then energy=energy-cost level=level+1 sound(6)
      elseif x>=cx and energy>=price and auto<99 then energy=energy-price auto=auto+1 sound(7)
      else sound(1) end
    end
    energy=min(999999,energy+add) score=min(999999,score+add)
    slot(2,energy) slot(3,level) slot(4,auto) slot(5,score)
    sector(cx,99,39,4,0,180,navy)
    sector(cx,99,39,4,t//24%360,180*min(1,energy/cost),mint)
    art(cx,91,3) label(cx,117,energy,2,gold)
    for i=1,2 do
      local u=i==1 and 78 or 156
      local need=i==1 and cost or price
      tile(u,161,72,30,energy>=need and mint or navy)
      local c=energy>=need and ink or snow
      label(u,155,i==1 and "TOCCO" or "AUTO",1,c)
      label(u,166,need,2,c)
    end
    return "+"..(level+1).." al tocco    +"..auto.." al sec"
  end
end)
