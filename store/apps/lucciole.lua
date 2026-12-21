return adventure(12,"Cattura solo le dorate",function()
  local u,v,target,timeout={},{}
  local function spawn()
    target=rand(4)
    for i=0,3 do u[i]=48+i*44+rand(9) v[i]=62+rand(60) end
    timeout=2250-90*score
  end
  spawn()
  local function height(i) return v[i]+4*sin(age*.286479+i*57.296) end
  local function step(dt)
    timeout=timeout-dt*1000
    if timeout<=0 and impact(u[target],height(target),false) then spawn() end
  end
  return function(tap,x,y,phase,bob)
    if tap and flash<=155 then
      for i=0,3 do
        if dist(x-u[i],y-height(i))<=20 then
          if impact(x,y,i==target) then spawn() end
          break
        end
      end
    end
    for i=0,3 do
      local a,b,g=u[i],height(i),i==target
      dot(a,b,12+phase,g and 0xcc914b or 0x663b83)
      dot(a,b,9,g and 0xffca50 or 0xb664cd)
      for d=-1,1,2 do
        local h=b-4-phase*3
        line(a+4*d,h,a+8*d,h,7,0xfff4e3)
      end
      line(a,b-2,a,b+2,9,0x332448)
      dot(a,b+3,4,g and 0xfff681 or 0xff91dc)
      if g then box(a-4,b-14,9,1,0xfff17b) box(a,b-18,1,9,0xfff17b) end
    end
    line(91,168,143,168,17,0x123450)
    line(91,165,143,165,15,0x54bd65)
    if flash>130 and pause<=0 then line(117,155,fx,fy,3,0xff8f97) end
    actor(117,153+bob/2,age%3200<140 and 1 or 0)
    box(83,179,68,3,0x132745)
    box(83,179,68*timeout/(2250-90*min(score,11)),3,0xffde65)
  end,step
end)
