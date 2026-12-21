local b,finish={},0
local rows={{1,2,3},{4,5,6},{7,8,9},{1,4,7},{2,5,8},{3,6,9},{1,5,9},{3,5,7}}
local function result()
  for i=1,8 do
    local l=rows[i]
    local v=b[l[1]]
    if v and v==b[l[2]] and v==b[l[3]] then return v end
  end
  for i=1,9 do if not b[i] then return 0 end end
  return 3
end
local function play(k)
  b[k]=1
  if result()~=0 then return end
  for side=2,1,-1 do
    for i=1,9 do
      if not b[i] then
        b[i]=side
        if result()==side then b[i]=2 return end
        b[i]=nil
      end
    end
  end
  local pick,count=5,0
  if b[5] then
    for i=1,9 do
      if not b[i] then
        count=count+1
        if rand(count)==0 then pick=i end
      end
    end
  end
  b[pick]=2
end
return game(function(tap,t,x,y)
  local k=cell(x,y,3)
  if tap and k and not b[k] and finish==0 then play(k) finish=result() end
  for i=0,8 do
    if b[i+1] then actor(73+i%3*44,76+i//3*44,b[i+1]-1) end
  end
  return ({"Tu sei X","Hai vinto!","Vince il POD","Pareggio"})[finish+1],""
end)
