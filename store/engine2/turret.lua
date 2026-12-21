return play(25,"Tocca la direzione per sparare",function()
  local enemies,wait,aim,beam={},0,0,0
  return function(tap,dt,x,y,a,r,e)
    wait=wait-dt beam=beam-dt
    if wait<=0 then
      enemies[#enemies+1]={a=rand(360),r=68}
      wait=1.14-score*.028
    end
    local shot=tap or (e==5 and beam<-.13)
    if shot and r>6 then aim=a beam=.10 sound(3) end
    if beam>0 then ray(aim,4,70,3,ice) end
    for i=#enemies,1,-1 do
      local q=enemies[i]
      q.r=q.r-dt*(14+score*.68)
      local u,v=at(q.a,q.r)
      dot(u,v,7,0x832356)
      tri(u-7,v-4,u+7,v-4,u,v+6,rose) box(u-2,v-2,4,2,gold)
      if q.r<=13 or (beam>0 and gap(q.a,aim)<13) then
        if q.r<=13 then hurt(u,v) else gain(u,v) end
        enemies[i]=enemies[#enemies] enemies[#enemies]=nil
      end
    end
    rail(17,1,navy)
    ray(aim,6,21,5,gold)
    art(cx,cy)
    return "Ondata "..(score//5+1).."  /  Mira col dito"
  end
end)
