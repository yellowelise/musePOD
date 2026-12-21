local rings={1+rand(7),1+rand(7),1+rand(7)}
local pads={0x39dfbc,red,0x809cff}
return game(function(tap,t,x,y,dt,a,r)
  if tap and r>=11 and r<=67 then
    local i=r<29.5 and 1 or r<48 and 2 or 3
    rings[i]=(rings[i]+1)%8
    if i>1 then rings[i-1]=(rings[i-1]+1)%8 end
    score=score+1
    won=rings[1]+rings[2]+rings[3]==0
    over=won
  end
  for i=3,1,-1 do
    local radius,bearing=20.5+18.5*(i-1),rings[i]*45
    dot(117,120,radius+6,pads[i])
    dot(117,120,radius-7,ink)
    for j=-18,18 do
      local u,v=sin(bearing+j),-cos(bearing+j)
      local x1,y1=117+u*(radius-6),120+v*(radius-6)
      line(x1,y1,x1+13*u,y1+13*v,3,ink)
    end
    point(bearing,radius,3,bearing==0 and white or 0x556487)
  end
  for i=0,7 do box(112+i*5//7,54+i,11-2*(i*5//7),1,white) end
  spark(117,120,7,gold)
  return "Ruota le aperture a ore 12",score
end)
