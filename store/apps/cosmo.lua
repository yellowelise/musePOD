return adventure(12,"Tocca la meteora",function()
  local dir,ob=rand(360),83
  local function rock() return (ob*cos(dir)+.5)//1,(.76*ob*sin(dir)+.5)//1 end
  local function step(dt)
    ob=ob-dt*(26+2*score)
    if ob<23 and impact(117,118,false) then dir=rand(360) ob=83 end
  end
  return function(tap,x,y,phase,bob)
    local u,v=rock()
    if tap and flash<=145 then
      local dx,dy=x-117,y-118
      local len=dist(dx,dy)
      if len>=10 then
        if dx*u+dy*v>0 and abs(dx*v-dy*u)<16*len then
          if impact(117+u,118+v,true) then dir=rand(360) ob=83 u,v=rock() end
        else flash=160 fx=x fy=y good=false end
      end
    end
    for i=0,14 do
      dot(17+i*37%202,52+(age//16+i*21)%130,i%2,0xe6ecff)
    end
    if flash>0 and pause<=0 then line(117,118,fx,fy,good and 2 or 1,good and 0x8afaff or 0xff8a82) end
    if not over then
      local a,b=117+u,118+v
      line(a,b,a+u/4,b+v/4,6,0xff783f)
      dot(a,b,12,0xffbc4d)
      dot(a,b,10,0x993755)
      dot(a-2,b-2,8,0xe26e52)
      dot(a+2,b+3,4,0x90314f)
      dot(a-4,b-4,3,0xb34144)
    end
    local scale=ob<44 and 1 or 2
    actor(117,118+bob,2-scale)
    local c=phase==0 and 0xffdc5c or 0x75faff
    box(117-scale,118+bob+5*scale,3*scale,scale,c)
    box(117,118+bob+6*scale,scale,scale,c)
  end,step
end)
