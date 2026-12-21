local bearing,target=0,85+rand(190)
return action(function(tap,dt)
  if tap and flash==0 then
    hit(gap(bearing,target)<=32-2*score)
    target=(bearing+90+rand(180))%360
  end
  local direction=score%2==0 and 1 or -1
  if not over then bearing=(bearing+dt*(98+10*score)*direction)%360 end
  local w=32-2*score
  arc(target,54,w,6,0x21a48b)
  arc(target,60,w,1,mint)
  for i=1,5 do point(bearing-direction*i*7,54,(9-i)//2,0x8394cb) end
  point(bearing,54,6,white)
  star(117,120,16,gold)
  return "Tocca nel settore verde"
end)
