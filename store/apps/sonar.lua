local tx,ty
repeat tx,ty=rand(207)-103,rand(207)-103 until dist(tx,ty)<=103
tx,ty=117+tx/2,120+ty/2
local px,py,radius={},{},{}
return game(function(tap,t,x,y,dt,a,r)
  if tap and r<=67 then
    score=score+1
    px[score],py[score],radius[score]=x,y,dist(x-tx,y-ty)
    won=radius[score]<=8.5
    over=won or score==8
  end
  if score==0 then
    for j=17,61 do
      local u,v=at(j,62)
      line(117,120,u,v,1,j==61 and mint or 0x175352)
    end
    spark(117,120,7,mint)
  end
  for i=1,score do
    if i>=score-1 then
      for j=0,354,6 do
        local u,v=px[i]+sin(j)*radius[i],py[i]-cos(j)*radius[i]
        if dist(u-117,v-120)<63.5 then dot(u,v,1,i==score and mint or 0x7787c6) end
      end
    end
    dot(px[i],py[i],2,i==score and gold or 0x91a3de)
  end
  if over then star(tx,ty,9,gold) end
  return score==0 and "Tocca per cercare la stella" or "Cerca sulla linea puntinata"
end)
