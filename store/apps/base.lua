-- Build selects the shared helpers used by each package (no runtime imports).
local mint,gold,red,blue,white,dim,purple,ink=0x62f5d0,0xffd054,0xff658c,0x88d2ff,0xffffff,0x354971,0xab92ff,0x10162b
local score,lives,goal,over,won=0,3,8,false,false
local age,pause,fx,fy,good=0,0,0,0,false
local last,running,flash=0,false,0

local function abs(a) return a<0 and -a or a end
local function min(a,b) return a<b and a or b end
local function max(a,b) return a>b and a or b end
local function dist(x,y) return sqrt(x*x+y*y) end
local function gap(a,b) return abs((a-b+180)%360-180) end
local function at(a,r) return 117+sin(a)*r,120-cos(a)*r end
local function point(a,r,size,color)
  local x,y=at(a,r)
  dot(x,y,size,color)
end
local function arc(a,r,w,n,c)
  local x,y=at(a-w,r)
  for i=-w+4,w+3,4 do
    local u,v=at(a+min(i,w),r)
    line(x,y,u,v,2*n+1,c)
    x,y=u,v
  end
end
local function spark(x,y,r,c)
  for i=-r,r do
    local w=(r+1)//(abs(i)+1)-1
    box(x-w,y+i,2*w+1,1,c)
  end
end
local function bolt(x,y,s,c)
  for d=-1,1,2 do
    for j=-2*s,12*s do
      local l=j-6*s
      local r=2*s+(j+2*s)*2//7
      box(x+(d==1 and l or -r),y-d*j,r-l+1,1,c)
    end
  end
end
local function star(x,y,r,c)
  -- Horizontal spans through the five points. Split the two lower tips.
  for j=-r,r*4//5 do
    local h=j/r
    local w=h<-.28 and (1+h)*.56 or h<.2 and .95-(h+.28)*.95 or .49+(h-.2)*.24
    local gap=h<.4 and 0 or (h-.4)*1.45*r
    local half=w*r//1
    if gap<1 then box(x-half,y+j,2*half+1,1,c)
    else
      local n=half-gap//1+1
      box(x-half,y+j,n,1,c)
      box(x+gap//1,y+j,n,1,c)
    end
  end
end
local function colors(i)
  return ({0x61e8cd,0xffb478,0xc0adff,0xff8ba7,blue,0xf7df77})[(i-1)%6+1]
end
local function shuffle(b)
  for i=#b,2,-1 do local j=rand(i)+1 b[i],b[j]=b[j],b[i] end
end
local function clear(b)
  for i=1,8 do
    local d=abs(b[i]-b[i%8+1])
    if d~=1 and d~=7 then return false end
  end
  return true
end
local function order()
  local b={1,2,3,4,5,6,7,8}
  repeat shuffle(b) until not clear(b)
  return b
end
local function hearts()
  for i=1,3 do
    local c,x=i<=lives and 0xff5873 or 0x594167,85+i*14
    box(x,10,8,3,c)
    box(x+1,9,2,1,c)
    box(x+5,9,2,1,c)
    for j=1,3 do box(x+j,12+j,8-2*j,1,c) end
  end
end
local function hit(ok)
  if ok then score=score+1 else lives=lives-1 end
  flash=ok and 200 or -260
  won=score==goal
  over=won or lives==0
end
local function cell(x,y,n)
  local w=n==4 and 38 or 44
  local i=(x-117+w*n//2)//w
  local j=(y-55)//43
  if i>=0 and i<n and j>=0 and j<3 and abs(x-117-(2*i-n+1)*w/2)<w/2-1 and abs(y-77-j*43)<=20 then
    return j*n+i+1
  end
end
local function game(draw)
  return function(event,t,x,y,ax,ay)
    local ms=min(t-last,100)
    last=t
    if not over then flash=flash>0 and max(0,flash-ms) or min(0,flash+ms) end
    local a,r=angle(x-117,y-120),dist(x-117,y-120)
    local hint,value=draw(event==4 and not over,t,x,y,over and 0 or ms*.001,a,r,event==5 and not over,ax,ay)
    if over then hint=won and "Hai vinto!" or "Fine partita" end
    return "",value or score.."/"..goal,hint,"","",0
  end
end
local function action(draw)
  return game(function(tap,t,x,y,dt,a,r,drag)
    local hint=draw(tap and r<=67,dt,a,r,drag)
    hearts()
    if flash~=0 then arc(0,65,180,1,flash>0 and mint or red) end
    return hint
  end)
end
-- Adventures share a fixed-step clock, feedback, pause and tap-to-replay.
local function impact(x,y,ok)
  fx,fy,flash,good=x,y,320,ok
  if ok then score=score+1 else lives=lives-1 pause=550 end
  won=score==goal
  over=won or lives==0
  return not over
end
local function adventure(limit,hint,init)
  goal=limit
  local draw,step=init()
  return function(e,t,x,y)
    local ms=min(t-last,100)
    last=t
    local tap=e==4 and pause<=0
    if over and e==4 and flash==0 then
      score,lives,over,won,age,pause,running=0,3,false,false,0,0,false
      draw,step=init()
      tap=false
      ms=0
    end
    if not over or flash>0 then age=age+ms end
    flash=max(0,flash-ms)
    if pause>0 then pause=pause-ms
    elseif running then
      while ms>0 and not over and pause<=0 do
        step(min(ms,10)*.001)
        ms=ms-10
      end
    end
    tap=tap and not over and pause<=0
    if tap then running=true end
    draw(tap,x,y,age//130%2,2*sin(age*.286479))
    if flash>0 then
      local d=(320-flash)/8
      for i=1,10 do
        local u,v=fx+cos(i*36)*d,fy+sin(i*36)*d+d*d/110
        local c=good and (i%2==1 and 0xffe863 or white) or 0xff7289
        local r=flash//115+1
        box(u-r,v,2*r+1,1,c)
        box(u,v-r,1,2*r+1,c)
      end
    end
    -- Keep the hint legible even over bright sky and snow.
    local w=over and 71 or #hint*2+9
    line(117-w,42,117+w,42,15,0x121a3a)
    hearts()
    if over then
      dot(117,116,20,ink)
      if won then star(117,116,13,gold)
      else
        for d=-1,1,2 do line(109,116+8*d,125,116-8*d,5,red) end
      end
    end
    return "",score.."/"..goal,over and (won and "Vittoria! Tocca per rigiocare" or "Fine partita. Tocca per rigiocare") or hint,"","",0
  end
end
