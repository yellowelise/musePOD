return play(16,"Tocca la pista della gemma",function()
  local head,lane,dest,clock=0,2,2,0
  local food,track=6,1
  local trail={46,45,44,43}
  local function occupied(k)
    for i=1,#trail do if trail[i]==k then return true end end
  end
  return function(tap,dt,x,y,a,r,e)
    if tap or e==5 then dest=r<35 and 1 or r<53 and 2 or 3 end
    clock=clock+dt
    if clock>.21-score*.006 then
      clock=0
      if dest~=lane then lane=lane+(dest>lane and 1 or -1)
      else head=(head+1)%24 end
      local key=head+(lane-1)*24
      if occupied(key) then
        hurt(cx,cy) trail={} dest=lane
      end
      local grow=food==head and track==lane
      if grow then
        local u,v=at(head*15,8+18*lane)
        gain(u,v)
        repeat food=rand(24) track=1+rand(3) until not occupied(food+(track-1)*24) and food~=head
      end
      for i=#trail+(grow and 1 or 0),2,-1 do trail[i]=trail[i-1] end
      trail[1]=key
    end
    for i=1,3 do rail(8+i*18,1,i==dest and ice or navy) end
    local u,v=at(food*15,8+track*18)
    gem(u,v,gold)
    for i=#trail,1,-1 do
      local p,q=at(trail[i]%24*15,26+trail[i]//24*18)
      dot(p,q,i==1 and 6 or 4,i==1 and mint or 0x41ae67)
      if i==1 then dot(p-2,q-1,1,ink) dot(p+2,q-1,1,ink) end
    end
  end
end)
