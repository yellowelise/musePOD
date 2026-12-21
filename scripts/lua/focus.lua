-- Focus. Il tempo scorre mentre la pagina e' aperta.
local running, start, elapsed = false, 0, 0
local function two(n)
  if n < 10 then return "0" .. n end
  return "" .. n
end

return function(event, ms)
  if event == 1 then
    if running then elapsed = elapsed + ms - start else start = ms end
    running = not running
  elseif event == 2 then
    running, elapsed = false, 0
  end
  local sec = (elapsed + (running and ms - start or 0)) // 1000
  local work = sec % 1800 < 1500
  local left = (work and 1500 or 1800) - sec % 1800
  local value = two(left // 60) .. ":" .. two(left % 60)
  return work and "Focus" or "Pausa", value, "25 min lavoro / 5 min pausa",
         running and "Pausa" or "Avvia", "Azzera", 100 - left * 100 // (work and 1500 or 300)
end
