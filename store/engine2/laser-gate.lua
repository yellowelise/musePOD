return play(18,"Sinistra salta, destra abbassa",function()
  local beam,high,pose,untilAt,passed=26,false,0,0,false
  return function(tap,dt,x)
    if tap and t>=untilAt then pose=x<cx and -1 or 1 untilAt=t+420 sound(3) end
    if t>untilAt then pose=0 end
    beam=beam+dt*(72+score*5)
    box(16,144,202,5,navy)
    for i=0,11 do box(21+i*17,144,7,2,ice) end
    local h=high and 114 or 136
    line(beam-24,h,beam,h,5,rose)
    line(beam-24,h,beam,h,1,snow)
    dot(beam,h,4,gold)
    art(cx,pose==-1 and 98 or pose==1 and 135 or 125,pose==1 and 2 or 3)
    if beam>=109 and not passed then
      if (high and pose==1) or (not high and pose==-1) then gain(cx,h) else hurt(cx,h) end
      passed=true
    end
    if beam>213 then beam=25 high=rand(2)==0 passed=false end
    label(72,166,"SALTA",2,ice) label(161,166,"GIU",2,mint)
  end
end)
