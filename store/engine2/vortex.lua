return play(16,"Inclina o trascina verso le gemme",function()
  local px,py,phase=0,0,0
  local gems={}
  for i=1,6 do gems[i]={r=14+i*9,a=60*i,bad=i%2==0} end
  return function(tap,dt,x,y,a,r,e,ax,ay)
    local d=t//4500%2==0 and 1 or -1
    phase=phase+d*dt*(47+score*3)
    if tap or e==5 then px=x-cx py=y-cy
    else px=px+ax*dt*1.9 py=py+ay*dt*1.9 end
    local m=max(1,dist(px,py)/65)
    px=px/m py=py/m
    for i=1,6 do
      local g=gems[i]
      g.r=g.r-dt*(7+score*.35)
      local b=g.a+phase
      local u,v=at(b,g.r)
      arc(g.r,1,b-d*25,22,navy)
      if g.bad then mine(u,v) else gem(u,v,gold) end
      local hit=dist(cx+px-u,cy+py-v)<10
      if g.r<5 or hit then
        if hit then
          if g.bad then hurt(u,v) else gain(u,v) end
        end
        g.r=67 g.a=rand(360)
      end
    end
    dot(cx+px,cy+py,6,mint) dot(cx+px,cy+py,3,ink)
  end
end)
