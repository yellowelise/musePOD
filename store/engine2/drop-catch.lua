return play(20,"Inclina o trascina il cestino",function()
  local pad,u,v,bad=117,117,54,false
  return function(tap,dt,x,y,a,r,e,ax)
    pad=clamp((tap or e==5) and x or pad+ax*2.7*dt,46,188)
    local height=176-(pad-117)*(pad-117)*.004
    for i=-70,70,7 do dot(117+i,176-i*i*.004,1,navy) end
    for j=0,10 do box(pad-15+j//2,height+j,30-j,1,j%3==0 and gold or 0xda752c) end
    box(pad-16,height,32,3,snow)
    v=v+dt*(50+score*4)
    if bad then mine(u,v)
    else
      dot(u,v,8,rose) dot(u-3,v-3,2,snow)
      line(u,v-7,u+4,v-11,3,mint)
    end
    local caught=abs(pad-u)<=16 and v>=height-5 and v<height+10
    if caught or v>189 then
      if caught==bad then hurt(u,v) elseif caught then gain(u,v) end
      u=48+rand(139) v=52 bad=rand(5)==0
    end
    return "Raccogli i frutti, evita le mine"
  end
end)
