return play(0,"Cibo, gioco e riposo",function()
  lives=-1
  local needs={slot(3),slot(4),slot(5)}
  if slot(2)==0 then needs={70,65,60} slot(2,1) end
  score=slot(6)
  local activity,last,untilAt=0,0,0
  return function(tap,dt,x,y)
    if t-last>4500 then
      last=t
      for i=1,3 do needs[i]=max(0,needs[i]-2) end
    end
    if tap and y>142 and t>untilAt then
      activity=x<92 and 1 or x<142 and 2 or 3
      untilAt=t+1150
      if needs[activity]<95 then score=score+1 end
      needs[activity]=min(100,needs[activity]+22)
      local other=activity%3+1
      needs[other]=max(0,needs[other]-5)
      sound(activity*2)
      burst(cx,100,mint)
    end
    if t>untilAt then activity=0 end
    for i=1,3 do
      local u=19+49*i
      bar(u-19,61,38,needs[i]/100,colors[i])
      tile(u,160,45,23,colors[i])
      label(u,160,({"CIBO","GIOCA","NANNA"})[i],2,ink)
      slot(i+2,needs[i])
    end
    slot(6,score)
    local bob=activity==2 and 12*sin(t*.65) or 2*sin(t*.24)
    line(cx-17,132,cx+17,132,7,ink)
    sprite(cx,106+bob,activity==3 and 3 or t//140%8,3)
    if activity==1 then gem(141,108,gold)
    elseif activity==3 then label(147,86,"ZZ",2,snow)
    elseif activity==2 then dot(155,102-bob,6,rose) end
    return needs[1]<25 and "Ho fame!" or needs[3]<25 and "Che sonno!" or "Prenditi cura di me"
  end
end)
