return adventure(10,"Tocca per saltare i ceppi",function()
  local y,vy,ob=150,0,174
  local function step(dt)
    vy=vy+515*dt
    y=y+vy*dt
    if y>=150 then y=150 vy=0 end
    ob=ob-(88+5*score)*dt
    if (abs(ob-67)<18 and y>131) or ob<47 then
      if impact(67,y,ob<47) then ob=220+rand(40) end
    end
  end
  return function(tap,x,v,phase,bob)
    if tap and y>=150 then vy=-207 end
    for i=0,10 do
      local u,h=(i*41-age//37)%234,87+(i*31+age//80)%66
      local r=i%3==0 and 2 or 1
      box(u-r,h,2*r+1,1,0xffdd85)
      box(u,h-r,1,2*r+1,0xffdd85)
      box((i*23-age//12)%234,164,5,2,0xfff29b)
    end
    line(55,161,79,161,7,0x271934)
    box(ob-8,144,16,18,0x3c1f3a)
    box(ob-6,146,11,14,0xae4a39)
    box(ob-6,147,3,13,0xe57c38)
    line(ob+2,154,ob+10,146,4,0x592538)
    line(ob-5,144,ob+5,144,9,0xffb348)
    line(ob-3,144,ob+3,144,5,0xb25438)
    box(ob-7,139,5,4,0xffdf62)
    if running and y>=150 then
      for i=0,3 do dot(49-(age//14+i*6)%20,157-i,1+i%2,0xf4af6e) end
    end
    actor(67,y-(running and 0 or bob),phase)
  end,step
end)
