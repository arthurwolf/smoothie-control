# Smoothieware V2 reviewer machines

Each machine directory contains a synthetic `config.ini` for the screen reviewer.
The files use V2 section and option names. Pins marked `nc` are deliberately
unwired. The files are fixtures for the reviewer, with no board pin assignment
or commissioned machine limits.

The reviewer passes each file through the machine service's interface-profile
parser. It also derives the panel's mock output mappings, axis inventory and
initial observations from the configured modules. The `[ui]` entries supply
presentation hints and, for the normalized router spindle, the simulated panel
mapping. They do not configure real Smoothieware commands.

| Config | Examples exercised |
|---|---|
| Cartesian printer | Three extruders, three separately commanded fans, heated bed, Cartesian grid, filament detector, player, display |
| Delta printer | Two extruders and fans, delta calibration and grid leveling |
| CoreXY printer | Two extruders and fans, chamber heater and light, three-point leveling |
| 5-axis CNC mill | XYZAB, probe, spindle, mist and flood coolant, handwheel, drilling cycles, button box |
| CNC router | XYZA, normalized spindle output, binary fan, grid probe, handwheel, display |
| PCB mill | XYZ, spindle, tool probing, grid leveling, coolant |
| CNC lathe | XZ, spindle, tool probing, coolant, electronic leadscrew and handwheel |
| Pick and place | XYZAB, separate nozzle vacuum and blow-off, probe |
| CO₂ laser cutter | XYZA, laser modulation, air assist, extraction and probe |
| Vinyl cutter | XY blade carriage and blade-lift output |
| Pen plotter | XY pen carriage and pen-lift output |
| No / one / three / many devices | 0, 1, 3 and 20 fans, switched outputs and hotends, to check that screens adapt |
| Paste dispenser | Extrusion without heaters; XYZ and probing |

Reference for option names and module layouts
[upstream Smoothieware V2 ConfigSamples](https://github.com/Smoothieware/SmoothieV2/tree/master/ConfigSamples).

## Coverage evidence

The fixture set represents the 40 named runtime sections found by scanning
literal `get_section` and `get_sub_sections` calls in the V2 firmware source.
The remaining literal, `dummy`, is a test section. The 41st fixture section is
the review-specific `ui` hint. This inventory measures section representation.
Hardware-only options and combinations such as pin routing, driver timing,
and network services are examples in the fixtures, with no hardware emulation.

Connected review snapshots now advertise each literal machine capability
looked up by the authored screens. The three authored query kinds (firmware
identity, homing, and machine configuration) have synthetic replies. Profile
and capabilities replies list the fixture axes and mapped outputs.
Leveling diagnostics, current reports, probe and stop transitions, and
temperature-triggered fan changes run entirely within the review simulation.
