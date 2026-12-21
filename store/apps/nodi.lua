local b,sel=order()
return game(function(tap,t,x,y,dt,a,r)
  if tap and r>=36 and r<=67 then
    local i=(a+22.5)//45%8+1
    if not sel then sel=i
    else
      if sel~=i then
        b[i],b[sel]=b[sel],b[i]
        score=score+1
        won=clear(b)
        over=won
      end
      sel=nil
    end
  end
  local index={}
  for i=1,8 do index[b[i]]=i end
  for i=1,8 do
    local j,k=index[i],index[i%8+1]
    local u,v=at(45*(j-1),52)
    local p,q=at(45*(k-1),52)
    local d=abs(j-k)
    line(u,v,p,q,3,(d==1 or d==7) and mint or purple)
  end
  for i=1,8 do
    local u,v=at(45*(i-1),52)
    dot(u,v,11,sel==i and white or ink)
    dot(u,v,9,colors(b[i]))
    spark(u,v,6,ink)
  end
  return sel and "Scegli la seconda stella" or "Scambia le stelle, sciogli i nodi",score
end)
