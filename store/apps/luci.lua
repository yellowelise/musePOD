local b={0,0,0,0,0,0,0,0,0}
local moves=0
local function flip(i)
  for j=0,8 do
    if abs(i//3-j//3)+abs(i%3-j%3)<=1 then b[j+1]=1-b[j+1] end
  end
end
local function left()
  local n=0
  for j=1,9 do n=n+b[j] end
  return n
end
for j=1,7 do flip(rand(9)) end
if left()==0 then flip(4) end
return game(function(tap,t,x,y)
  local k=cell(x,y,3)
  if tap and k and left()>0 then flip(k-1) moves=moves+1 end
  for i=0,8 do actor(73+i%3*44,77+i//3*43,b[i+1]) end
  return left()==0 and "Risolto in "..moves.." mosse" or "Spegni la griglia  /  "..moves,""
end)
