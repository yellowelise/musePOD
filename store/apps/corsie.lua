local bearing,target,lane,slot=0,180,1,0
goal=12
return action(function(tap,dt)
  if tap then
    if running then lane=1-lane end
    running=true
  end
  if running and not over then
    local step=dt*(88+7*score)
    local remaining=(target-bearing)%360
    bearing=(bearing+step)%360
    if remaining<=step then
      hit(slot==lane)
      target=(bearing+130+rand(100))%360
      slot=rand(2)
    end
  end
  local x,y=at(target,32+22*slot)
  star(x,y,8,gold)
  x,y=at(target,54-22*slot)
  dot(x,y,7,red)
  for s=-1,1,2 do line(x-3,y-3*s,x+3,y+3*s,2,ink) end
  for i=3,0,-1 do point(bearing-i*9,32+22*lane,6-i,i==0 and mint or 0x409490) end
  point(bearing,32+22*lane,2,white)
  return running and "Cambia pista per le stelle" or "Tocca per partire"
end)
