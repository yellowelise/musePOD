return play(0,"Trascina per rastrellare la sabbia",function()
  lives=-1
  local strokes,n,prev,last={},0,nil,0
  return function(tap,dt,x,y,a,r,e)
    dot(cx,cy,68,0x684944) dot(cx,cy,65,0xecc88a)
    for j=0,60 do dot(68+j*11%98,80+j*31%79,1,0xe1b979) end
    if tap or e==10 or r>60 then prev=nil end
    if (tap or e==5) and r<=60 and (not prev or dist(x-prev.x,y-prev.y)>2) then
      if prev then
        strokes[n%112+1]={prev.x,prev.y,x,y}
        n=n+1
        score=n//8
        if t-last>450 then sound(3+rand(5)) last=t end
      end
      prev={x=x,y=y}
    end
    for i=1,#strokes do
      local q=strokes[i]
      for j=-3,3,3 do
        line(q[1]+j,q[2],q[3]+j,q[4],1,0xb68756)
        line(q[1]+j+1,q[2]+1,q[3]+j+1,q[4]+1,1,0xffdfaa)
      end
    end
    for i=1,3 do
      local u,v=at(i*120,44)
      dot(u,v,9,0x535269) dot(u-2,v-2,6,0x9086a3)
    end
    art(148,151,1)
    return "Segui il respiro"
  end
end)
