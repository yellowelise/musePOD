local seq,step,pos,lit,off,watch={},500,1,0,0,true
for i=1,24 do seq[i]=1+rand(4) end
local function pad(i)
  local sx,sy=i%2==0 and 1 or -1,i>2 and 1 or -1
  local c=ink
  if i==lit then
    c=({0x129686,0xbe385f,0x5550b6,0xc17a22})[i]
    for j=0,60 do
      local inner=j>=14 and 0 or sqrt(196-j*j)
      local outer=sqrt(3600-j*j)
      box(117+sx*(2+(sx==1 and inner or outer)),120+sy*(j+2),outer-inner+1,1,white)
    end
  end
  local x,y=117+sx*30,120+sy*30
  if i==1 then star(x,y,11,c)
  elseif i==2 then
    dot(x-5,y-3,6,c) dot(x+5,y-3,6,c)
    for j=0,9 do box(x+j-10,y+j,21-2*j,1,c) end
    dot(x-5,y-5,1,i==lit and white or red)
  elseif i==3 then
    dot(x,y,10,c)
    dot(x+4,y-4,8,i==lit and white or 0x809cff)
    spark(x+5,y-4,5,c)
  else
    bolt(x,y,1,c)
  end
end
return game(function(tap,t,x,y)
  if off>0 and t>=off then lit=0 off=0 end
  if watch and t>=step then
    if lit>0 then lit=0 step=t+220
    elseif pos>score+1 then watch=false pos=1
    else lit=seq[pos] pos=pos+1 step=t+470 end
  elseif tap and not watch and lives>0 then
    local u,v=abs(x-117)-2,abs(y-120)-2
    local r=u*u+v*v
    if u>=0 and v>=0 and r>=196 and r<=4096 then
      lit=(y>120 and 3 or 1)+(x>117 and 1 or 0)
      off=t+160
      if lit~=seq[pos] then lives=0
      elseif pos==score+1 then
        score=score+1
        if score<24 then step=t+500 watch=true pos=1 else lives=0 end
      else pos=pos+1 end
    end
  end
  for i=1,4 do pad(i) end
  local n=min(score+1,24)
  if n>9 then num(111,120,n//10,white) end
  num(n>9 and 123 or 117,120,n%10,white)
  if lives==0 then return score==24 and "Perfetto!" or "Fine  /  "..score.." sequenze","" end
  return watch and "Osserva  /  "..n.." di 24" or "Ripeti la sequenza",""
end)
