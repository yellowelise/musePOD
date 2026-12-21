return play(10,"Salta verso il pianeta vicino",function()
  local left,theta,air,px,py,vx,vy=true,180,false
  local function planet(first)
    return first and 67 or 167,first and 135 or 94
  end
  return function(tap,dt)
    local u,v=planet(left)
    local tx,ty=planet(not left)
    for j=1,2 do
      local a,b=planet(j==1)
      dot(a,b,21,j==1 and violet or ice)
      dot(a-4,b-4,15,j==1 and 0x7560bc or 0x3086ae)
      dot(a+7,b-9,5,navy)
      sector(a,b,30,1,0,180,gold)
    end
    if not air then
      theta=(theta+dt*(83+score*9))%360
      px=u+sin(theta)*29 py=v-cos(theta)*29
      vx=sin(theta)*100 vy=-cos(theta)*100
      line(px,py,px+vx*.19,py+vy*.19,2,gold)
      if tap then air=true sound(5) end
    else
      local d=max(1,dist(px-tx,py-ty))
      vx=vx+(tx-px)*dt*86/d vy=vy+(ty-py)*dt*86/d
      px=px+vx*dt py=py+vy*dt
      if d<30 then
        gain(px,py) left=not left air=false theta=angle(px-tx,py-ty)
      elseif px<16 or px>218 or py<49 or py>184 then hurt(px,py) air=false end
    end
    art(px,py,1)
  end
end)
