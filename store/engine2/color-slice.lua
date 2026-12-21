return play(20,"Ruota lo scudo sul colore",function()
  local pad,aim,d,red=0,rand(360),70,true
  return function(tap,dt,x,y,a,r,e)
    if tap or e==5 then pad=a end
    arc(35,8,pad,88,rose)
    arc(35,8,pad+180,88,ice)
    ray(pad,8,24,2,rose)
    ray(pad+180,8,24,2,ice)
    d=d-dt*(22+score*1.7)
    local u,v=at(aim,d)
    if red then mine(u,v) else gem(u,v,ice) end
    if d<=39 then
      if gap(aim,red and pad or pad+180)<88 then gain(u,v) else hurt(u,v) end
      aim=(aim+75+rand(210))%360 d=71 red=rand(2)==1
    end
    return "Il rosso segue il dito"
  end
end)
