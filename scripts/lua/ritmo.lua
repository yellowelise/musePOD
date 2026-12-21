-- Ritmo. Prova a fermarti al centro della barra.
local start, result, best = 0, nil, nil
return function(event, ms)
  if event == 2 then start, result = ms, nil end
  local p = (ms - start) // 10 % 200
  if p > 100 then p = 200 - p end
  if event == 1 and not result then
    result = p
    local points = p <= 50 and p * 2 or (100 - p) * 2
    if not best or points > best then best = points end
  end
  return "Ritmo", (result or p) .. "%", result and "Record " .. best .. "/100" or "Ferma la barra al 50%",
         "Stop", "Riprova", result or p
end
