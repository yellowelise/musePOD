local b,stack,pos,nextAt,moves={[10]=true},{10},10,450,0
local dirs={-1,1,-9,9}
while #stack>0 do
  local k=stack[#stack]
  local pick,count=nil,0
  for j=1,4 do
    local d=dirs[j]
    local n=k+2*d
    if n>=10 and n<=70 and not b[n] and (abs(d)==9 or k//9==n//9) then
      count=count+1
      if rand(count)==0 then pick=n end
    end
  end
  if pick then
    b[(k+pick)//2],b[pick]=true,true
    stack[#stack+1]=pick
  else stack[#stack]=nil end
end
local function xy(i) return 61+i%9*14,68+i//9*14 end
return game(function(tap,t,x,y,dt,a,r,drag,ax,ay)
  local u,v=xy(pos)
  if tap then ax=(x-u)*100 ay=(y-v)*100 end
  if pos~=70 and (tap or t>=nextAt) then
    if abs(ax)>=16 or abs(ay)>=16 then
      local d=abs(ax)>abs(ay) and (ax>0 and 1 or -1) or (ay>0 and 9 or -9)
      if b[pos+d] then pos=pos+d moves=moves+1 end
    end
    nextAt=t+(tap and 500 or 185)
  end
  for i=0,80 do
    if not b[i] then
      local p,q=xy(i)
      local c=0x8379ec
      dot(p,q,4,c)
      if i%9<8 and not b[i+1] then box(p,q-4,14,9,c) end
      if i<72 and not b[i+9] then box(p-4,q,9,14,c) end
    end
  end
  dot(159,166,8,0x493a36)
  star(159,166,7,gold)
  u,v=xy(pos)
  dot(u,v,6,0x0c827b)
  dot(u,v-1,5,mint)
  dot(u-2,v-3,1,white)
  return pos==70 and "Uscita in "..moves.." mosse" or "Inclina o tocca verso la stella",""
end)
