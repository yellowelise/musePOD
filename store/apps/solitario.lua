local function jump(mask,i,j)
  local d=(j-i)%10
  if d~=2 and d~=8 then return end
  local pair=(1<<i)|(1<<((i+(d==2 and 1 or -1))%10))
  if mask&pair==pair and mask&(1<<j)==0 then return (mask~pair)|(1<<j) end
end
local function choose(mask)
  local pick,count=nil,0
  for i=0,9 do
    for d=-2,2,4 do
      local m=jump(mask,i,(i+d)%10)
      if m then
        count=count+1
        if rand(count)==0 then pick=m end
      end
    end
  end
  return pick
end
local mask,sel=1<<rand(10)
goal=0
for step=1,6 do
  local next=choose(mask~1023)
  if not next then break end
  mask=next~1023
  goal=goal+1
end
local history={[0]=mask}
return game(function(tap,t,x,y,dt,a,r)
  if tap and r<18 then
    if score>0 then score=score-1 end
    mask=history[score]
    sel=nil
  elseif tap and r>=36.5 and r<=67 then
    local i=(a+18)//36%10
    if mask&(1<<i)~=0 then
      if sel==i then sel=nil else sel=i end
    elseif sel then
      local next=jump(mask,sel,i)
      if next then
        score=score+1
        mask=next
        history[score]=mask
        sel=nil
        won=score==goal
        over=won
      else flash=-250 end
    end
  end
  local free,can=false,false
  for i=0,9 do
    local u,v=at(i*36,52)
    local ok=sel and jump(mask,sel,i)
    if jump(mask,i,(i+2)%10) or jump(mask,i,(i+8)%10) then free=true end
    dot(u,v,11,sel==i and (flash<0 and red or gold) or ok and mint or 0x415279)
    dot(u,v,9,ink)
    if mask&(1<<i)~=0 then
      dot(u,v,7,0x56cace)
      dot(u-2,v-2,2,0xdbffff)
    elseif ok then spark(u,v,6,mint) can=true end
  end
  return not free and "Blocco! Tocca il centro" or not sel and "Salta fino a una sola biglia" or can and "Tocca la stella" or "Scegli un'altra biglia",goal+1-score
end)
