return play(12,"Trascina sul bordo per parare",function()
  local pad,u,v,vx,vy,broken=180,0,39,23,-59,{}
  return function(tap,dt,x,y,a,r,e)
    if (tap or e==5) and r>15 then pad=a end
    rail(67,1,navy)
    arc(67,6,pad,32,mint)
    for i=1,12 do
      if not broken[i] then arc(30,10,(i-1)*30,13,colors[i%6+1]) end
    end
    for i=1,4 do
      u=u+vx*dt/4 v=v+vy*dt/4
      local d=dist(u,v)
      local b=angle(u,v)
      local k=near(b,12)
      local proj=u*vx+v*vy
      local outer=d>=57 and proj>0
      if outer and gap(b,pad)>35 then
        hurt(cx+u,cy+v)
        u,v,vx,vy=0,39,23,-59
      elseif outer or (d<=34 and d>=16 and not broken[k]) then
        if not outer then broken[k]=true gain(cx+u,cy+v) end
        local spin=outer and ((b-pad+180)%360-180)*.75 or 0
        vx,vy=vx-2*proj*u/(d*d)-spin*v/d,vy-2*proj*v/(d*d)+spin*u/d
        local f=(65+score*4)/dist(vx,vy)
        vx,vy=vx*f,vy*f
      end
    end
    for i=1,3 do dot(cx+u-vx*i*.04,cy+v-vy*i*.04,4-i,ice) end
    dot(cx+u,cy+v,4,snow)
  end
end)
