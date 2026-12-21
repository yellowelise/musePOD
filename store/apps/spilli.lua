local b,bearing={0,180},90
return action(function(tap,dt)
  if tap and flash==0 then
    local pin=(180-bearing)%360//1
    local ok=true
    for i=1,#b do if gap(pin,b[i])<18 then ok=false end end
    if ok then b[#b+1]=pin end
    hit(ok)
  end
  if not over then bearing=(bearing+dt*(52+6*score))%360 end
  for i=1,#b do
    local x,y=at(bearing+b[i],43.5)
    line(117,120,x,y,2,0x8394cb)
    dot(x,y,5,i<=2 and red or mint)
  end
  dot(117,120,22,0x7461c8)
  dot(117,120,17,0x413b87)
  spark(117,120,10,gold)
  line(117,180,117,169,2,gold)
  for i=0,4 do box(117-i,168+i,2*i+1,1,gold) end
  dot(117,179,4,gold)
  return "Lancia senza colpire gli spilli"
end)
