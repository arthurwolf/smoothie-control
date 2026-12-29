# Check a touch-probe measurement

**Probe routines** appears on the Probe page when the connected profile reports a configured probe and at least one supported operation. A panel can show the probe input without offering automatic motion. Smoothie Control also needs a host that can check the fitted tool, available travel, clearance and controller state.

## Which routines can run?

| Connection | Available measurements |
| --- | --- |
| Smoothie Bench with a stock probe | X edge, Y edge, outside corner, Z surface, edge angle, part presence, box centre, stock envelope, outside width, rotated rectangle, surface map, surface inclination and repeatability |
| Smoothie Bench with an axial setter and a compatible cutter | Tool length, tool wear and breakage check |
| Standalone controller without independent tool and clearance feedback | No automatic cycles |
| Offline replay | All 41 recorded routines, read-only |

These are the limits of each connection. A missing input, stale position or unconfirmed tool can prevent a listed operation from starting. The current Smoothieware v2 connection cannot verify writes to individual tool slots. Record calibration and tool measurements separately before leaving the session.

To read the probe input on Raspberry Pi, configure the axes and enable **Homing and endstop reports** in the controller profile. If the controller supplies a probe reading, **Probe and reference** shows **Probe open** or **Probe triggered**. Neither reading enables automatic probing.

## Read the setup

In a simulated session with a qualified host, choose **Probe routines**, a group and an operation. For a bolt circle, enter the bolt count, pitch circle diameter and individual hole diameter before setting the search travel. The drawing shows the intended layout. The controller has yet to find the holes.

For **Z surface**, X spot and Y spot are absolute machine coordinates in millimetres. Check both even if the probe is already above the workpiece. A value of zero specifies machine zero on that axis. Clearance Z is also an absolute machine coordinate. Search is a distance.

For **Z plate**, enter the thickness and the calibrated vertical distance from the reported probe point to the bottom of the tip. Use zero only when the controller already reports the contact point. The host must confirm this correction. A reported Z of −35.5 mm with a 1.5 mm correction and a 3 mm plate gives a surface Z of −40 mm.

Use **Extra settings** to choose repeated touches, agreement limits and whether to measure only. Read the measurement name and unit beside the target. For example, Bolt circle checks the pitch diameter in millimetres. Rotated rectangle checks rotation in degrees. Check the saved values each time you change the probe or machine. A restored setting does not restore permission to move.

In the browser, **Session only** means you should expect to re-enter the settings after closing the panel. Smoothie Bench distinguishes a replacement probe in the same slot by its assembly identity. If a save fails, return to that tool and use **Retry** before closing the session. If the panel reports **Settings changed elsewhere**, Retry preserves the other panel's changes. Record your edits before reloading the saved settings.

On a Raspberry Pi, **Session only** means you should record your settings before changing tools or reconnecting. Smoothieware can report `T0` without knowing which tool is fitted. The standalone panel cannot use that number to restore probe settings.

## Review and read back a result

1. Choose **Review** and check the values. **Check** requests fresh controller readings. Check the travel limits on all three axes and the number of touches. If Check fails, inspect the active tool, homing, probe signal, work system and clearance. A paused or suspended file also prevents probing, even if the axes are idle.
2. **Start** begins motion. The displayed position comes from controller status reports. “Last” and a hollow marker identify the last observed position between replies. The leg number and direction identify the current move. **Probe input unknown** means the panel has no current switch reading. Dashed paths show intended travel. Hatched material marks uncertain geometry. A contact report supplies the measured point, even when the probe has since withdrawn.
3. At a tool or indexing prompt, read the requested slot or angle. **Resume** checks the observed change before continuing. Selecting a tool number alone cannot confirm which holder is in the spindle.
4. Read the result and the proposed change to G54 through G59. **Discard** drops the pending proposal. **Apply** writes the displayed work offset. Wait for **Offsets verified** before relying on it. A measured length or radius alone does not update a tool table or activate compensation.
5. In **History**, select two compatible results with both X and Y coordinates to compare their straight-line distance. Only points from the same session can be compared. **Active G54** with **Target G55** means G54 was active during measurement and the write addressed G55. Check the write outcome to see whether it took effect.

### Earlier sessions

The browser stores up to 40 reports and 40 measured XY points for each controller profile and endpoint. Older points can outlast their full reports. Entries marked **Earlier** are read-only. A saved report shows the last outcome the panel recorded. Check the controller registers before relying on a previous offset, especially after an interrupted write.

| Panel or message | History storage | Limit or check |
| --- | --- | --- |
| Browser | Local browser storage | 40 reports and 40 XY points |
| ESP32-S3 firmware | Writable SD card, per controller profile, firmware version and endpoint | 40 reports and 40 XY points, tested with host storage only |
| **Session only** | Current connection | No persistent copy of new readings |
| **Card changed** | Different card or remounted volume | No overwrite |
| **Save unverified** | Write attempted | Readback failed or card changed |

If the heading says **Archive changed elsewhere**, another panel updated the saved copy. Record any new readings before closing this panel.

### Read a stock scan

**Box centre** and **Stock envelope** search outward from the starting point in both directions along X and Y. **Outside width** uses only the selected axis. Start near the middle of a solid, flat top. A hole in the search path could look like the end of the stock.

A solid dot marks a contact. An open ring marks where the downward search reached its limit without contact. For example, on a centred 30 mm square with 10 mm spacing, the probe touches the top at 10 mm and reaches the limit at 20 mm. The panel keeps those two markers visible while the probe lifts, moves farther out and descends beside the stock.

The probe then moves inward to measure the wall. If the stock is off centre, the two sides can take different numbers of samples. The panel uses the opposing wall measurements to find the centre. If a required wall contact fails, the panel stops and leaves the work offset unchanged.

## If motion or readback stops

**Offsets verified** means the controller returned the requested values and every other work offset stayed unchanged. The panel also checks G59.1 through G59.3, which probing cannot write.

Check the active work system and all three axes again after a reset. In the simulated six-fork mill with `config-override = false`, G54 read X160 Y100 Z−40 mm before the board restarted and zero on all three axes afterward. The panel never restores an old offset automatically.

**Stop** requests a controller stop. It cannot replace an emergency stop. Check actual motion, the probe signal and machine state before any recovery move.

If the panel says **Offset write unverified**, the controller may already have changed the offset. Use **Read offsets** while the session is available. That action reads the registers without repeating the write. After a lost connection, compare the controller's registers with the pre-run values before starting another operation. Discarding a result cannot undo an issued write.

## Host limits

The controller transcript tests exercise the shared coordinator and Review page for all 41 routines. They supply simulated sensor feedback. Standalone panels without a qualified feedback provider cannot execute these cycles. The experimental Smoothie Bench connection checks stock with a fitted 2 mm probe. On the simulated fork mill, a compatible table setter and a clamped library end mill can instead provide axial length, wear and breakage measurements. These compare against the catalogue projection. The setter model cannot measure cutter diameter. It does not qualify a physical machine.

### Simulated six-fork mill

**Fit T1 probe** is specific to the Smoothie Bench six-fork mill. It requires the empty spindle at machine home, a probe in the first fork and a closed drawbar. **Check** reads the position and sensors. **Start** moves the simulated spindle to the fork. Selecting T1 alone leaves the probe in the rack.

The panel checks the drawbar and holder after clamping. If either reading disagrees with the expected state, the sequence stops. Inspect the spindle and fork in Machine View before moving again. **Close** clears the report and leaves the tool where it is.

**Fit T1 cutter** appears on the simulated six-fork mill with the fixed setter and the 6 mm three-flute end mill in the first fork. Start with the spindle empty at home and the drawbar closed. Use **Check** and **Start** as for the probe. Wait for **Cutter fitted** before closing the report.

The following example uses the Bench fixture with the setter at X22 Y150, its top at Z−20 and a 30 mm gauge offset. These coordinates and feeds apply only to this simulation.

1. With Z at 0, jog Y to 150 mm, then X to 20 mm. Keep the spindle off.
2. Open **Tool length**. Set tool 1, estimated length 36 mm, start uncertainty 1 mm, search 3 mm and feed 150 mm/min.
3. In **Review**, verify the search and feed. The default 15 mm search would exceed the pad travel. Select **Check**. If Start stays hidden, inspect the settings and clamp feedback.
4. Select **Start**. The reported contact should be X22 Y150 Z−14 mm. The panel subtracts the zero-length gauge position of −50 mm from −14 mm to give **T1 length 36 mm**. Check that Z returns to 0. This measurement leaves the work offsets unchanged.

## Compare a cutter with its reference

**Tool wear** and **Breakage check** subtract the measured length from the reference. For example, a 39.9 mm measurement against a 40 mm reference gives a loss of 0.1 mm. That exceeds the default wear limit of 0.05 mm but stays below the default breakage limit of 1 mm. Both checks preserve the reference.

If **Breakage check** reports **Tool hold**, closing the report leaves Start, Resume and console commands blocked. Inspect the cutter and repeat **Breakage check** for the same slot on the same machine. Keep the stored length and setter position unchanged. Use the same loss limit or a smaller one. The new length must be within that distance of the reference in either direction and pass any additional tolerance check.

The hold belongs to the running Smoothie Control machine service. It survives a reconnect within that service. It cannot stop another controller client or survive restarting the service.

On a host that supports **Length compensation**, **Change** uses the opposite sign. It shows the measured length minus the stored length, or −0.1 mm in this example. **Tool table unchanged** means the result has not been applied. The current Bench connection offers only Tool length, Tool wear and Breakage check for the axial setter.
