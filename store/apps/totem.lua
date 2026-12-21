return adventure(10,"Tocca per posare il blocco",function()
  local left,span={[0]=79},{[0]=76}
  local px,w,dir=52,76,1
  running=true
  local function step(dt)
    px=px+dir*(66+6*score)*dt
    if px<17 then dir=1 px=17 end
    if px>217-w then dir=-1 px=217-w end
  end
  local function block(l,y,n,i)
    box(l,y,n,10,0x292041)
    box(l+1,y+1,n-2,7,i%2==1 and 0x27b2a1 or 0x328aaa)
    box(l+1,y+1,n-2,2,0x84f1ce)
    for j=6,n-4,10 do
      box(l+j-2,y+4,5,3,0x156074)
      box(l+j,y+4,1,2,0xffd164)
    end
  end
  return function(tap,x,v,phase)
    if tap then
      local base,k=left[score],px//1
      local l,r=max(k,base),min(k,base)+w
      if abs(k-base)<=4 then l=base r=base+w end
      local ok=r-l>=7
      if ok then
        w=r-l
        left[score+1],span[score+1]=l,w
      end
      if impact(l,160-10*score,ok) then
        dir=score%2==1 and -1 or 1
        px=dir>0 and 17 or 217-w
      end
    end
    for i=0,15 do box(15+i*39%201,172-(age//28+i*39)%115,2,3,0xffda73) end
    for i=0,score do block(left[i],166-10*i,span[i],i) end
    if not over then
      local h=156-score*10
      block(px,h,w,score+1)
      actor(px+w/2,h-(h>80 and 12 or 6),h>80 and 0 or 1)
    elseif won then actor(left[10]+w/2,58,1) end
  end,step
end)
