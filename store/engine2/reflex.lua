return play(20,"Punta la lancetta sul numero",function()
  local aim,want,due=0,1+rand(6),2400
  return function(tap,dt,x,y,a,r,e)
    if tap or e==5 then aim=a end
    for i=1,6 do
      local p,q=at((i-1)*60,50)
      dot(p,q,13,colors[i]) label(p,q,i,2,ink)
    end
    ray(aim,17,36,3,snow)
    dot(cx,cy,16,colors[want]) label(cx,cy,want,3,ink)
    arc(68,3,0,(due-t)*180/(2400-70*score),gold)
    if t>=due or ((tap or e==5) and r>22) then
      if t>=due then hurt(cx,cy)
      elseif near(aim,6)==want then gain(x,y)
      elseif tap then hurt(x,y)
      else return "Cerca il numero al centro" end
      want=(want+rand(5))%6+1
      due=t+2400-70*score
    end
  end
end)
