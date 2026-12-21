return play(20,"Tocca a sinistra o a destra",function()
  local ship,dir,delay,rocks=0,1,0,{}
  return function(tap,dt,x,y)
    if tap then dir=x<cx and -1 or 1 end
    ship=(ship+dir*dt*(87+score*2))%360
    rail(51,2,navy)
    dot(cx,cy,19,0x443175)
    dot(cx-3,cy-3,15,violet)
    dot(cx-8,cy-7,4,0x8461b5)
    delay=delay-dt
    if delay<=0 and not over then
      local dir=rand(2)==0 and -1 or 1
      rocks[#rocks+1]={a=rand(360),d=dir,r=dir==1 and 14 or 74}
      delay=1.1-score*.029
    end
    for i=#rocks,1,-1 do
      local q=rocks[i]
      q.r=q.r+q.d*dt*(23+score)
      local u,v=at(q.a,q.r)
      ray(q.a,q.r,q.r-10*q.d,3,rose)
      dot(u,v,6,0xff8844) dot(u-1,v-1,4,0x87404e)
      if not q.past and abs(q.r-50)<9 and gap(q.a,ship)<14 then
        hurt(u,v) q.past=true
      elseif not q.past and (q.r-50)*q.d>9 then gain(u,v) q.past=true end
      if q.r>76 or q.r<10 then rocks[i]=rocks[#rocks] rocks[#rocks]=nil end
    end
    for i=1,5 do bead(ship-dir*i*6,50,4-i//2,ice) end
    local u,v=at(ship,50)
    art(u,v)
  end
end)
