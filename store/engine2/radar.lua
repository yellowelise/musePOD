return play(18,"Trascina il raggio sui segnali",function()
  local b,target,life,lock=0,rand(360),3,0
  local radius=45
  return function(tap,dt,x,y,a,r,e)
    if (tap or e==5) and r>8 then b=a end
    local limit=3-score*.1
    life=life-dt
    if gap(b,target)<13 then lock=lock+dt else lock=0 end
    local u,v=at(target,radius)
    if lock>=.16 or life<=0 then
      if lock>=.16 then gain(u,v) else hurt(u,v) end
      target=(target+65+rand(230))%360 radius=25+rand(37) life=3-score*.1 lock=0
    end
    for j=1,4 do rail(16*j,1,0x246665) end
    for j=0,3 do ray(90*j,0,64,1,0x246665) end
    arc(63,64,b-10,15,0x197466)
    ray(b,1,65,2,mint)
    bead(target,radius,4,gold)
    local p,q=at(target,radius)
    sector(p,q,6+t//80%7,1,0,180,gold)
    arc(69,3,0,max(1,180*life/limit),life<.7 and rose or mint)
  end
end)
