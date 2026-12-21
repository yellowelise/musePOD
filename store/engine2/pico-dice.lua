return play(5,"Tieni i dadi e rilancia",function()
  local dice,hold,tries,rival,cooldown={},{},0,0,0
  local function roll()
    for i=1,5 do if not hold[i] then dice[i]=1+rand(6) end end
    tries=tries+1
    sound(3+tries)
  end
  local function round()
    rival=15+rand(7)+score tries=0 hold={} roll()
  end
  round()
  return function(tap,dt,x,y)
    local sum=0
    for i=1,5 do sum=sum+dice[i] end
    if tap and t>cooldown then
      if y<140 then
        for i=1,5 do
          if abs(x-117-(i-3)*34)<16 then hold[i]=not hold[i] sound(4) end
        end
      elseif x<117 and tries<3 then roll()
      else
        if sum>rival then gain(cx,cy) else hurt(cx,cy) end
        cooldown=t+500 round()
      end
    end
    label(cx,76,"RIVALE "..rival,2,rose)
    sum=0
    for i=1,5 do
      local u,v=117+(i-3)*34,110+(hold[i] and -5 or 0)
      tile(u,v,30,30,hold[i] and gold or snow)
      local n=dice[i] sum=sum+n
      if n%2==1 then dot(u,v,2,ink) end
      for d=-1,1,2 do
        if n>1 then dot(u+7*d,v+7*d,2,ink) end
        if n>3 then dot(u+7*d,v-7*d,2,ink) end
        if n==6 then dot(u+7*d,v,2,ink) end
      end
    end
    tile(78,157,63,23,tries<3 and ice or navy)
    label(78,157,"TIRA "..(3-tries),2,ink)
    tile(155,157,69,23,mint) label(155,157,"OK "..sum,2,ink)
    return "Supera il rivale in tre lanci"
  end
end)
