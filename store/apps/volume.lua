return function(e,t)
  local v=volume()
  if e==1 and v>0 then v=volume(v-5) elseif e==2 and v<100 then v=volume(v+5) end
  return "Volume",v.."%",v==0 and "Audio spento" or "Altoparlante","-5","+5",v
end
