return play(18,"Ruota lo scudo verso le eruzioni",function()
  lives=-1
  local pad,heat,target,d=0,35,rand(360),20
  return function(tap,dt,x,y,a,r,e)
    if tap or e==5 then pad=a end
    d=d+dt*(22+score*1.6)
    heat=max(0,heat-dt*4)
    for j=1,10 do ray(36*j+t*.04,10,19+3*sin(j*72+t*.32),3,0xff8a30) end
    dot(cx,cy,16,gold) dot(cx-3,cy-3,10,0xffeb91)
    arc(61,6,pad,34,ice)
    arc(d,6,target,12,rose)
    ray(target,18,d,3,0xff8540)
    if d>=56 then
      local u,v=at(target,55)
      if gap(target,pad)<34 then gain(u,v) heat=max(0,heat-8)
      else heat=heat+38 burst(u,v,rose) sound(1) end
      target=(target+80+rand(200))%360 d=20
    end
    arc(68,3,0,heat*1.8,heat>70 and rose or gold)
    if heat>=100 then over=true end
    return "Calore "..(heat//1).."%"
  end
end)
