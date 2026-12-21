return play(24,"Tocca a ritmo nella zona verde",function()
  local beat,hit=0,false
  return function(tap,dt)
    local bpm=68+score*2
    beat=beat+dt*bpm/60
    if beat>=1 then
      if not hit then hurt(cx,cy) end
      beat=beat-1 hit=false
    end
    if tap and not hit then
      hit=true
      if abs(beat-.75)<.145 then gain(cx,cy) else hurt(cx,cy) end
    end
    rail(61,6,navy) arc(61,6,270,52,mint)
    bead(beat*360,58,5,snow)
    art(cx,cy-7,abs(beat-.75)<.14 and 4 or 3)
    label(cx,cy+22,bpm.." BPM",2,mint)
  end
end)
