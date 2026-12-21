return play(5,"Ferma il tempo a memoria",function()
  local start,target,result,delay=0,3000,nil,0
  local function clock(ms)
    local h=ms//10%100
    return ms//1000 .."."..(h<10 and "0" or "")..h
  end
  return function(tap,dt)
    local elapsed=t-start
    if result then
      label(cx,cy,result,3,gold)
      if t>=delay and not over then start=t target=1500+rand(10)*250 result=nil end
      return "Scarto dal tempo richiesto"
    end
    label(cx,91,clock(target).." S",2,gold)
    label(cx,130,elapsed<target//3 and clock(elapsed) or "?.??",4,mint)
    rail(61,2,navy)
    if tap or elapsed>target+1200 then
      local delta=abs(elapsed-target)
      result=delta.." MS" delay=t+1300
      if delta<=350-45*score then gain(cx,cy) else hurt(cx,cy) end
    end
    return "Tolleranza "..(350-45*score).." ms"
  end
end)
