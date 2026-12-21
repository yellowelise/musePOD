return play(0,"Scorri per unire le tessere",function()
  lives=-1
  local b,top={},1
  for i=1,9 do b[i]=0 end
  local function spawn()
    local empty={}
    for i=1,9 do if b[i]==0 then empty[#empty+1]=i end end
    if #empty>0 then b[empty[rand(#empty)+1]]=max(1,top-5)+(rand(6)==0 and 1 or 0) end
  end
  spawn() spawn()
  local function move(dx,dy)
    local changed=false
    local h=abs(dx)>abs(dy)
    local reverse=(h and dx or dy)>0
    for j=0,2 do
      local ids,out,last={},{},0
      for i=0,2 do
        local k=reverse and 2-i or i
        local idx=1+(h and 3*j+k or j+3*k)
        ids[i+1]=idx
        local n=b[idx]
        if n>0 then
          if #out>last and out[#out]==n then
            last=#out out[last]=n+1
            score=score+(1<<(n+1))
            top=max(top,n+1)
          else out[#out+1]=n end
        end
      end
      for i=1,3 do
        local v=out[i] or 0
        if b[ids[i]]~=v then changed=true b[ids[i]]=v end
      end
    end
    if changed then spawn() sound(6) end
    if top>=11 then over=true won=true return end
    for i=1,9 do
      if b[i]==0 or (i%3~=0 and b[i]==b[i+1]) or b[i]==b[i+3] then return end
    end
    over=true
  end
  return function(tap,dt,x,y,a,r,e,ax,ay,dx,dy)
    if e==10 and max(abs(dx),abs(dy))>=12 then move(dx,dy) end
    for i=0,8 do
      local u,v,n=75+i%3*42,76+i//3*42,b[i+1]
      tile(u,v,39,39,n>0 and colors[(n-1)%8+1] or navy)
      if n>0 then label(u,v,1<<n,n<7 and 3 or 2,ink) end
    end
    return "Unisci fino a 2048"
  end
end)
