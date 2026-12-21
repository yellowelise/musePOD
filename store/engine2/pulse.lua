return play(15,"Tocca quando i cerchi coincidono",function()
  local radius,wait=0,0
  return function(tap,dt)
    rail(62,6,navy)
    rail(60,2,mint)
    art(cx,cy)
    if t>wait then
      radius=radius+dt*(38+score*3)
      if radius>=2 then rail(radius,3,abs(radius-59)<6 and gold or violet) end
      if tap or radius>67 then
        if abs(radius-59)<=6 then gain(cx,cy) else hurt(cx,cy) end
        radius=0 wait=t+250+rand(400)
      end
    end
  end
end)
