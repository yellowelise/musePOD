return play(8,"Tocca i due anelli per allinearli",function()
  local a,b,light=90,225,0
  return function(tap,dt,x,y,bearing,r,e)
    if (tap or e==5) and r>12 then
      if r<42 then a=bearing else b=bearing end
    end
    local sun=t*(.009+.002*score)%360
    local w=25-score*2
    for i=1,2 do
      local h=i==1 and a or b
      arc(i==1 and 34 or 58,11,h+180,180-w,i==1 and violet or ice)
    end
    local ok=gap(a,sun)<=w and gap(b,sun)<=w
    light=ok and light+dt or 0
    ray(sun,9,gap(a,sun)>w and 23 or ok and 70 or 47,3,gold)
    dot(cx,cy,11,gold) dot(cx-2,cy-2,8,ink)
    bead(sun,68,4,gold)
    if light>.45 then gain(cx,cy) a=sun+95 b=sun+234 light=0 end
    return "Apri un varco al raggio dorato"
  end
end)
