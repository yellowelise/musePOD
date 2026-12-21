local b,sel=order()
return game(function(tap,t,x,y,dt,a,r)
  if tap and r>=34 and r<=67 then
    local i=(a+22.5)//45%8+1
    if b[i]>score then
      sel=i
      hit(b[i]==score+1)
    end
  end
  hearts()
  for i=1,8 do
    local u,v=at(45*(i-1),52)
    local done=b[i]<=score
    local visible=score==0 or done or over
    dot(u,v,12,i==sel and flash<0 and red or done and mint or visible and 0xc0adff or dim)
    if visible then num(u,v,b[i],ink) else spark(u,v,6,0xa7bcec) end
  end
  if not over then num(117,120,score+1,mint) end
  return score==0 and "Ricorda i numeri, poi tocca 1" or "Continua in ordine"
end)
