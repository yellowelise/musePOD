return play(0,"Tocca o tieni per la bandiera",function()
  lives=-1
  local bombs,open,flags={}, {}, {}
  local first,hold=true,false
  local function neighbours(i)
    local result={}
    local ring=(i-1)//8
    for j=max(0,ring-1),min(2,ring+1) do
      for d=-1,1 do
        local k=j*8+(i-1+d)%8+1
        if k~=i then result[#result+1]=k end
      end
    end
    return result
  end
  local function count(i)
    local n,b=0,neighbours(i)
    for j=1,#b do if bombs[b[j]] then n=n+1 end end
    return n
  end
  local function reveal(i)
    local q={i}
    local pos=1
    while pos<=#q do
      local k=q[pos] pos=pos+1
      if not open[k] and not flags[k] then
        open[k]=true
        if bombs[k] then over=true sound(1) return end
        score=score+1
        if count(k)==0 then
          local b=neighbours(k)
          for j=1,#b do if not open[b[j]] then q[#q+1]=b[j] end end
        end
      end
    end
    if score>=20 then won=true over=true end
    sound(5)
  end
  return function(tap,dt,x,y,a,r,e)
    local idx=near(a,8)+(r<32 and 0 or r<50 and 8 or 16)
    if tap then hold=false end
    if e==9 and not open[idx] then flags[idx]=not flags[idx] hold=true sound(3) end
    if e==10 and not hold and r>=13 and r<70 and not flags[idx] then
      if first then
        first=false
        local cells={}
        for i=1,24 do if i~=idx then cells[#cells+1]=i end end
        shuffle(cells)
        for i=1,4 do bombs[cells[i]]=true end
      end
      reveal(idx)
    end
    for i=1,24 do
      local b,d=(i-1)%8*45,23+(i-1)//8*18
      local u,v=at(b,d)
      arc(d+8,16,b,21,open[i] and ink or flags[i] and gold or 0x37577d)
      if over and bombs[i] then mine(u,v)
      elseif open[i] then label(u,v,count(i),2,mint)
      elseif flags[i] then label(u,v,"!",2,ink) end
    end
    return "4 mine  /  Pressione lunga"
  end
end)
