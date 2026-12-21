return play(10,"Ascolta e ripeti sui settori",function()
  local seq,n,index,show,due,lit,off={},4,1,true,500,0,0
  local function round()
    n=min(8,4+score//2)
    seq={}
    for i=1,score+2 do seq[i]=1+rand(n) end
    show=true index=1 due=t+500
  end
  round()
  return function(tap,dt,x,y,a,r)
    if t>off then lit=0 end
    if show and t>=due then
      if index>#seq then show=false index=1
      else
        lit=seq[index] sound(lit) index=index+1
        off=t+300 due=t+500-score*12
      end
    elseif not show and tap and r>=21 and r<=72 then
      lit=near(a,n) off=t+160 sound(lit)
      if lit~=seq[index] then hurt(x,y) show=true index=1 due=t+600
      elseif index==#seq then gain(x,y) round()
      else index=index+1 end
    end
    for i=1,n do
      local b=(i-1)*360/n
      arc(65,40,b,180/n-3,i==lit and snow or colors[i])
      local u,v=at(b,45)
      label(u,v,i,2,ink)
    end
    label(cx,cy,#seq,3,mint)
    return show and "Guarda e ascolta" or "Ripeti la sequenza"
  end
end)
