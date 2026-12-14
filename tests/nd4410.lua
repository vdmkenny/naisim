-- Runs nd4410.bin (16K words) on MAME's nd4410 machine from 0200 and writes all of memory after RUNTIME seconds.
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local f = assert(io.open("nd4410.bin", "rb"))
local image = f:read("a")
f:close()
for a = 0, #image // 2 - 1 do
	mem:write_u16(a, image:byte(2 * a + 1) << 8 | image:byte(2 * a + 2))
end
cpu.state["PC"].value = tonumber("200", 8)
-- the ADC's conversion gain and group switches, as their settings in the machine configuration
if os.getenv("GAIN") then
	manager.machine.ioport.ports[":adc:GAIN"].fields["Conversion gain"].user_value = tonumber(os.getenv("GAIN"))
	manager.machine.ioport.ports[":adc:GROUP"].fields["Group"].user_value = tonumber(os.getenv("GROUP"))
end

local finish = tonumber(os.getenv("RUNTIME"))
local started = false
emu.register_frame_done(function()
	local now = manager.machine.time:as_double()
	if not started and now > 0.04 then
		started = true
		manager.machine.ioport.ports[":PANEL"].fields["START"]:set_value(1)
	elseif now >= finish then
		local out = assert(io.open("nd4410.result", "w"))
		for a = 0, 16383 do
			out:write(string.format("%04o\n", mem:read_u16(a)))
		end
		out:close()
		manager.machine:exit()
	end
end)
