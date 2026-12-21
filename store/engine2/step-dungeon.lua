return play(5,"Tocca o scorri per esplorare",function()
  local pos,b,seen=1,{},{}
  local function stage()
    b={} seen={} pos=1
    local idx={}
    for i=2,24 do idx[#idx+1]=i end
    shuffle(idx)
    for i=1,4+score do b[idx[i]]=1 end
    for i=10,12 do b[idx[i]]=2 end
    b[25]=3
  end
  stage()
  return function(tap,dt,x,y,a,r,e,ax,ay,dx,dy)
    if e==10 then
      local col,row=(pos-1)%5,(pos-1)//5
      if max(abs(dx),abs(dy))<8 then dx=x-117+26*(2-col) dy=y-118+26*(2-row) end
      if abs(dx)>abs(dy) then col=clamp(col+(dx<0 and -1 or 1),0,4)
      else row=clamp(row+(dy<0 and -1 or 1),0,4) end
      pos=1+row*5+col
      local item=b[pos] b[pos]=nil
      if item==1 then hurt(x,y)
      elseif item==2 then lives=min(3,lives+1) sound(6)
      elseif item==3 then gain(x,y) stage() end
    end
    for i=1,25 do
      local u,v=65+(i-1)%5*26,66+(i-1)//5*26
      if abs((i-1)%5-(pos-1)%5)+abs((i-1)//5-(pos-1)//5)<=1 then seen[i]=true end
      tile(u,v,24,24,seen[i] and 0x45406c or 0x1b2440)
      if i==pos then art(u,v)
      elseif seen[i] then
        if b[i]==1 then
          tile(u,v,16,12,rose)
          for d=-1,1,2 do
            tri(u+7*d,v-3,u+7*d,v-9,u+2*d,v-5,gold)
            box(u+4*d-1,v-2,3,3,ink)
          end
        elseif b[i]==2 then label(u,v,"+",3,mint)
        elseif b[i]==3 then
          for j=1,4 do box(u-8,v+9-j*4,j*4,3,gold) end
        end
      else dot(u,v,1,navy) end
    end
    return "Scale in basso a destra"
  end
end)
