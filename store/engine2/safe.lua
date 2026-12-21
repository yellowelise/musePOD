return play(6,"Gira il disco e tocca il centro",function()
  local key,bearing,prev=rand(24),0,-1
  return function(tap,dt,x,y,a,r,e)
    if (tap or e==5) and r>=21 then bearing=near(a,24)-1 end
    local d=gap(key*15,bearing*15)
    if prev~=bearing then sound(8-min(7,d//15)) prev=bearing end
    for i=0,23 do
      ray(i*15,52,i%3==0 and 64 or 59,2,bearing==i and gold or ice)
    end
    rail(48,4,navy)
    arc(48,4,0,180-d,d==0 and mint or gold)
    ray(bearing*15,25,51,3,rose)
    dot(cx,cy,21,navy)
    label(cx,cy,bearing,3,snow)
    if tap and r<20 then
      if d==0 then gain(x,y) key=(key+1+rand(23))%24
      else hurt(x,y) end
    end
    return d==0 and "Verde! Tocca il centro" or "Cerca la nota piu alta"
  end
end)
