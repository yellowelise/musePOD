local b={1,1,2,2,3,3,4,4,5,5,6,6}
shuffle(b)
local first,second,hide,moves=nil,nil,0,0
local function card(x,y,v)
  local c=colors(v)
  box(x-17,y-13,35,27,c)
  box(x-11,y-19,23,39,c)
  for i=-1,1,2 do
    for j=-1,1,2 do dot(x+11*i,y+13*j,6,c) end
  end
  if v==1 then
    dot(x,y,9,ink)
    line(x-11,y+5,x+11,y-5,5,c)
    line(x-11,y+5,x+11,y-5,3,ink)
    dot(x-3,y-4,2,c)
  elseif v==2 then
    dot(x,y,10,ink)
    dot(x+4,y-4,8,c)
    spark(x+5,y-4,5,ink)
  elseif v==3 then
    for i=-1,1,2 do dot(x+5*i,y-3,6,ink) end
    for j=0,9 do box(x+j-10,y+j,21-2*j,1,ink) end
    dot(x-6,y-5,2,c)
  elseif v==4 then
    bolt(x,y,1,ink)
  elseif v==5 then
    dot(x,y-2,7,ink)
    box(x-9,y,18,3,c)
    line(x-9,y+4,x+9,y+4,7,ink)
    for i=-1,1 do dot(x+i*6,y+4,1,c) end
    dot(x-2,y-5,1,c)
  else star(x,y,11,ink) end
end
return game(function(tap,t,x,y)
  if second and t>=hide then
    if b[first]==b[second] then
      b[first],b[second]=nil,nil
      score=score+1
    end
    first,second=nil,nil
  end
  local k=cell(x,y,4)
  if tap and k and b[k] and not second and k~=first then
    if first then second=k hide=t+650 moves=moves+1 else first=k end
  end
  for i=1,12 do
    local u,v=60+(i-1)%4*38,77+(i-1)//4*43
    if not b[i] then dot(u,v,2,dim)
    elseif i==first or i==second then card(u,v,b[i])
    else actor(u,v,0) end
  end
  return (score==6 and "Completato in " or "Trova le coppie  /  ")..moves,score.."/6"
end)
