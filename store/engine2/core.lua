-- Shared cartridge runtime. Logical origin is at the centre of the playable disc.
local cx,cy=117,118
local ink,navy,mint,ice,gold,rose,violet,snow=0x090f22,0x263457,0x54f7c7,0x67ccff,0xffd052,0xff5476,0xb094ff,0xfff8ec
local colors={mint,rose,gold,ice,violet,0xff8a48,0xb6f965,0xf18df0}
local score,lives,goal,over,won,t,flash,fx,fy,bonus=0,3,0,false,false,0,0,0,0,0
local function abs(x) return x<0 and -x or x end
local function min(a,b) return a<b and a or b end
local function max(a,b) return a>b and a or b end
local function clamp(x,l,h) return max(l,min(h,x)) end
local function dist(x,y) return sqrt(x*x+y*y) end
local function gap(a,b) return abs((a-b+180)%360-180) end
local function near(a,n) return ((a*n/360+.5)//1%n+1)|0 end
local function at(a,r) return cx+r*sin(a),cy-r*cos(a) end
local function bead(a,r,w,c)
  local x,y=at(a,r)
  dot(x,y,w,c)
end
local function rail(r,w,c) sector(cx,cy,r,w,0,180,c) end
local function arc(r,w,a,half,c) sector(cx,cy,r,w,a//1,half,c) end
local function ray(a,r1,r2,w,c)
  local x,y=at(a,r1)
  local u,v=at(a,r2)
  line(x,y,u,v,w,c)
end
local function tile(x,y,w,h,c)
  box(x-w//2+2,y-h//2,w-4,h,c)
  box(x-w//2,y-h//2+2,w,h-4,c)
end
local function gem(x,y,c)
  tri(x,y-6,x-5,y,x+5,y,c)
  tri(x,y+6,x-5,y,x+5,y,c)
  box(x-2,y-2,3,2,snow)
end
local function mine(x,y)
  dot(x,y,7,rose)
  for i=-1,1,2 do line(x-3,y-3*i,x+3,y+3*i,2,ink) end
end
local function art(x,y,s) sprite(x,y,t//120%8,s or 2) end
local function bar(x,y,w,f,c)
  box(x,y,w,4,navy)
  box(x,y,clamp(f,0,1)*w,4,c)
end
local function burst(x,y,c)
  fx,fy,flash,bonus=x,y,340,c
end
local function gain(x,y,n)
  if over then return end
  score=score+(n or 1)
  burst(x,y,gold)
  sound(4+score%5)
  if goal>0 and score>=goal then over=true won=true end
end
local function hurt(x,y)
  if over then return end
  lives=lives-1
  sound(1)
  burst(x,y,rose)
  if lives<=0 then over=true end
end
local function shuffle(b)
  for i=#b,2,-1 do local j=rand(i)+1 b[i],b[j]=b[j],b[i] end
end
local function play(target,tip,init)
  local run,last,active,finish,startX,startY=nil,0,false,0,0,0
  local touched=false
  goal=target
  return function(e,ms,x,y,ax,ay)
    local dt=clamp(ms-last,0,100)
    last=ms
    if not active then
      rail(60,1,navy)
      for i=0,5 do bead(ms*.04+i*60,60,2,colors[i+1]) end
      sprite(cx,101+sin(ms*.22)*2,ms//120%8,4)
      label(cx,137,"TOCCA PER INIZIARE",2,mint)
      label(cx,154,"RECORD "..slot(1),1,gold)
      if e==4 then
        score,lives,t,flash,over,won=0,3,0,0,false,false
        run=init()
        active=true touched=false
        startX,startY=x,y
        sound(4)
      end
      return "","",tip,"","",0
    end
    if e==4 then startX,startY=x,y touched=true end
    if not touched then e=0 end
    if over then dt=0 e=e==4 and 4 or 0 end
    t=t+dt
    local a,r=angle(x-cx,y-cy),dist(x-cx,y-cy)
    local hint,value=run(e==4 and not over,dt/1000,x,y,a,r,over and 0 or e,ax,ay,x-startX,y-startY)
    if score>slot(1) then slot(1,score) end
    if flash>0 then
      local d=(340-flash)/12
      for j=0,7 do
        dot(fx+cos(j*45)*d,fy+sin(j*45)*d+d*d*.01,flash//160+1,bonus)
      end
      flash=flash-dt
    end
    if lives>=0 then
      for i=1,3 do
        local u,c=89+i*14,i<=lives and rose or navy
        dot(u-2,12,2,c) dot(u+2,12,2,c)
        tri(u-4,12,u+4,12,u,17,c)
      end
    end
    if over then
      if finish==0 then finish=ms end
      tile(cx,cy,134,48,ink)
      label(cx,110,won and "VITTORIA" or "FINE",3,won and gold or rose)
      label(cx,130,"RECORD "..slot(1),2,mint)
      hint="Tocca per rigiocare"
      if ms-finish>500 and e==4 then
        score,lives,t,flash,over,won=0,3,0,0,false,false
        run=init()
        touched=false finish=0
      end
    end
    return "",value or (goal>0 and score.."/"..goal or ""..score),hint or tip,"","",0
  end
end
