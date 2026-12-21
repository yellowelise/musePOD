return adventure(10,"Tocca la corsia con la stella",function()
  local px,dest,ob,g=117,117,118,rand(3)
  local function step(dt)
    px=px+min(305*dt,max(-305*dt,dest-px))
    ob=ob+dt*(32+2*score)
    if ob>=155 and impact(px,155,abs(px-69-48*g)<24) then ob=104 g=rand(3) end
  end
  local function pine(u)
    line(u-12,ob,u+12,ob,9,0x5987c1)
    box(u-2,ob-18,5,18,0x12405d)
    for k=2,0,-1 do
      local len=4*(k+3)
      for j=0,len-1 do
        local w,h=j*2//3,ob-36+k*7+j
        local snow=j<len*2//3
        box(u-w,h,2*w+1,1,snow and 0xe4fdff or 0x12405d)
        box(u-w,h,w,1,snow and white or 0x176c69)
      end
    end
  end
  return function(tap,x,y,phase)
    if tap then dest=x<94 and 69 or x>140 and 165 or 117 end
    for i=0,2 do
      local u=69+48*i
      if i==g then
        dot(u,ob-9,11,0x672c69)
        dot(u,ob-9,9,0xfb7227)
        box(u-7,ob-10,15,3,0xffff80)
        box(u-1,ob-16,3,15,0xffff80)
      else pine(u) end
    end
    for i=0,39 do box(11+i*37%213,48+(i*61+age//17)%132,2,2,white) end
    line(px-17,170,px+17,170,9,0x6a9cce)
    for i=-1,1,2 do line(px+i*11,169,px+i*15,184,3,0xf0ffff) end
    actor(px,155,phase)
  end,step
end)
