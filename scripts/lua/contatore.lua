-- Contatore
local n = 0
return function(event, ms)
  if event == 1 and n > 0 then n = n - 1 end
  if event == 2 then n = n + 1 end
  return "Contatore", "" .. n, "Obiettivo 20", "-1", "+1", n * 5
end
