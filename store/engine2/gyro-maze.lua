return play(3,"Inclina o trascina verso il centro",function()
  local u,v,dx,dy=0,63,0,0
  local gates={0,90,240}
  return function(tap,dt,x,y,a,r,e,ax,ay)
    if tap or e==5 then ax=x-cx-u ay=y-cy-v end
    dx=dx*(1-4*dt)+clamp(ax,-45,45)*dt*6
    dy=dy*(1-4*dt)+clamp(ay,-45,45)*dt*6
    local w=26-score*4
    local nu,nv=u+dx*dt,v+dy*dt
    local d,b=dist(nu,nv),angle(nu,nv)
    local old=dist(u,v)
    local allow=d<=64
    for i=1,3 do
      local h=gates[i]+t*(.018+score*.006)*(i==2 and -1 or 1)
      local z=i*17
      arc(z+1,3,h+180,180-w,colors[i+2])
      bead(h,z,2,mint)
      if gap(b,h)>w-5 and (d-z)*(old-z)<=0 and d~=old then allow=false end
    end
    if allow then u,v=nu,nv else
      local f=(dx*nu+dy*nv)/max(1,d*d)
      dx=dx-f*nu dy=dy-f*nv
    end
    rail(68,2,navy)
    gem(cx,cy,gold)
    dot(cx+u,cy+v,5,mint) dot(cx+u-1,cy+v-2,2,snow)
    if dist(u,v)<8 then gain(cx,cy) u=0 v=63 dx=0 dy=0 end
  end
end)
