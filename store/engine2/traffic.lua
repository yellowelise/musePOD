return play(16,"Tocca per entrare nella rotonda",function()
  local cars={{a=100,c=2},{a=250,c=4}}
  local wait=0
  local function car(u,v,c)
    tile(u,v,13,10,c)
    box(u-3,v-4,6,6,ink) box(u-2,v-3,4,3,ice)
    box(u-4,v+3,2,2,gold) box(u+2,v+3,2,2,gold)
  end
  return function(tap,dt)
    box(cx-12,cy+43,25,29,navy)
    rail(61,25,navy)
    for i=0,11 do arc(50,1,30*i,7,snow) end
    dot(cx,cy,32,0x236658)
    for i=0,4 do bead(i*72,21,6,0x379b65) end
    local clear=true
    for i=#cars,1,-1 do
      local q=cars[i]
      q.a=q.a+dt*(72+score*5)
      local u,v=at(q.a,49)
      car(u,v,colors[q.c])
      if gap(q.a,180)<23 then clear=false end
      if q.a>530 and q.c~=2 and q.c~=4 then
        cars[i]=cars[#cars] cars[#cars]=nil
      end
    end
    car(cx,cy+68,mint)
    if tap and t>wait then
      wait=t+260
      if clear then cars[#cars+1]={a=180,c=1} gain(cx,cy+48)
      else hurt(cx,cy+48) end
    end
  end
end)
