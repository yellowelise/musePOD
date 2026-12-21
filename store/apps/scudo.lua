local paddle,target,d=0,90+rand(180),60
goal=10
return action(function(tap,dt,a,r,drag)
  if (tap or drag) and r>=12 then paddle=a running=true end
  if running then
    d=d-dt*(18+2*score)
    if d<=31 then
      hit(gap(target,paddle)<=38)
      target=(target+65+rand(230))%360
      d=60
    end
  end
  arc(paddle,29,38,3,mint)
  arc(paddle,62,12,1,mint)
  local x,y=at(target,d)
  local u,v=at(target,62)
  line(x,y,u,v,2,0xbf4f6c)
  dot(x,y,6,red)
  dot(x-1,y-1,3,gold)
  return running and "Blocca le meteore" or "Tocca il bordo per difenderti"
end)
