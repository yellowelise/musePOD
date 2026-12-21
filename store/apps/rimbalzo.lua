local paddle,x,y,vx,vy=0,0,0,40,-85
goal=10
local function step(dt)
  x=x+vx*dt
  y=y+vy*dt
  local len=dist(x,y)
  if len<106 then return end
  local impact=angle(x,y)
  local ok=gap(impact,paddle)<=35
  hit(ok)
  if not ok then
    x,y,vx,vy=0,0,40,-85
    running=false
    return
  end
  local nx,ny=x/len,y/len
  local proj=vx*nx+vy*ny
  local spin=((impact-paddle+180)%360-180)*1.5
  vx,vy=vx-2*proj*nx-spin*ny,vy-2*proj*ny+spin*nx
  local gain=(100+9*score)/dist(vx,vy)
  vx,vy=vx*gain,vy*gain
  x,y=nx*105,ny*105
end
return action(function(tap,dt,a,r,drag)
  if (tap or drag) and r>=12 then paddle=a running=true end
  while dt>0 and running and not over do
    step(min(.01,dt))
    dt=dt-.01
  end
  arc(paddle,60,35,3,mint)
  if running then
    for i=1,3 do dot(117+(x-vx*i*.042)/2,120+(y-vy*i*.042)/2,(8-i)//2,0x4a6d9d) end
  elseif not over then
    for i=1,5 do point(angle(vx,vy),10*i,1,0x8294bb) end
  end
  dot(117+x/2,120+y/2,5,gold)
  dot(115+x/2,118+y/2,2,white)
  return running and "Segui la palla sul bordo" or "Tocca il bordo per servire"
end)
