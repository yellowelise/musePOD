return adventure(7,"Tocca per nuotare in alto",function()
  local y,vy,ob,g=112,0,169,100+rand(29)
  local function step(dt)
    vy=vy+214*dt
    y=y+vy*dt
    if y<54 then y=54 vy=0 end
    if y>174 then y=174 vy=0 end
    ob=ob-dt*(48+4*score)
    if (abs(ob-65)<22 and abs(y-g)>27) or ob<42 then
      if impact(65,y,ob<42) then
        if not good then y=112 vy=0 end
        ob=224 g=100+rand(29)
      end
    end
  end
  local function branch(h,d)
    local top,bottom=d<0 and 47 or h,d<0 and h or 183
    box(ob-7,top,15,bottom-top+1,0x733779)
    box(ob-6,top,8,bottom-top+1,0xe34f88)
    box(ob-4,top,2,bottom-top+1,0xff9f85)
    for s=-1,1,2 do
      local v=h+d*(s<0 and 17 or 28)
      if v>=48 and v<=182 then
        line(ob,v,ob+s*10,v-d*7,6,0xff7185)
        line(ob+s*10,v-d*7,ob+s*10,v-d*13,5,0xff7185)
        dot(ob+s*10,v-d*14,3,0xffc48f)
      end
    end
    dot(ob,h,7,0xff7086)
    dot(ob-2,h-d*2,4,0xffae93)
  end
  return function(tap,x,v,phase,bob)
    if tap then vy=-86 end
    for i=0,12 do
      local u,h=14+i*53%204+bob,178-(age//39+i*i*7+37*i)%119
      dot(u,h,3,0x7ee6e8)
      dot(u,h,2,0x2297bb)
      box(u-1,h-1,2,1,white)
    end
    branch(g-43,-1)
    branch(g+43,1)
    for i=0,3 do dot(46-(age//35+i*6)%22,y-4+i*3,1+i%2,0xa6f7ec) end
    actor(65,y+(running and 0 or bob),phase)
  end,step
end)
