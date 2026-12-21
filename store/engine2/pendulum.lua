return play(12,"Ferma il pendolo nella zona oro",function()
  local next,lock=30+rand(300),0
  return function(tap,dt)
    local a=180+162*sin(t*(.077+.004*score))
    local w=29-score*1.6
    rail(61,10,navy)
    arc(61,10,next,w,mint)
    arc(61,10,next,w/3,gold)
    ray(a,0,56,2,ice)
    bead(a,56,7,snow) bead(a,56,4,violet)
    art(cx,cy)
    if tap and t>lock then
      local u,v=at(a,56)
      if gap(a,next)<=w then gain(u,v,gap(a,next)<w/3 and 2 or 1) else hurt(u,v) end
      lock=t+300 next=30+rand(300)
    end
    return "Verde +1     Oro +2"
  end
end)
