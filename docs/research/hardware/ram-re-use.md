# External RAM for an STM32H745 board, and re-using second-hand SDR RAM

Research conversation of 2026-11-14. Context: a display project built around the STM32H745 (the same MCU as the Smoothieboard v2) that needs a lot of fast external RAM. Each section below is one question from Arthur followed by the answer given. Figures marked "from memory" were not checked against the datasheet; prices are search-snippet snapshots of unknown date.

---

## 1. Question

> if I design a board around the stm32h745, what is the maximum amount of extenal ram I can wire, and at what speed compared to the onboard ram, and/or compared to the flash we have on the smoothieboard v2? could I have both external frash and external ram? this assuames ALSO wiring in a display, this would be for a display project that needs lost of fast exernal ram and that uses the same mcu as the somothieboard v2

### Answer

Yes, you can have both external RAM and external flash on the STM32H745, and they don't compete for the same peripheral. These figures are from memory of the reference manual (RM0399), not checked against the datasheet. Check them before you commit to a schematic.

#### Maximum external RAM

The RAM goes on the **FMC** (Flexible Memory Controller), which supports SDRAM, SRAM/PSRAM, NOR and NAND.

- **Address space:** two SDRAM banks of 256 MB each, so **512 MB** is the addressing ceiling. Parts of that size aren't practical.
- **Practical maximum:** a 32-bit bus built from two 16-bit chips gives 128 MB with 512 Mbit chips. 1 Gbit parts would give 256 MB, but they are rare, so plan on 64–128 MB.
- **Type:** SDR SDRAM only. The H745 has no DDR/LPDDR controller.
- **HyperRAM and octal PSRAM:** the H745 has no OctoSPI, so these aren't possible. Those parts need an H723/H735, H7A3 or H7R/S.

#### Speed compared with on-chip RAM

| Memory | Approx. peak bandwidth | Latency |
|---|---|---|
| ITCM/DTCM (M7, 192 KB) | core clock, 480 MHz, 64-bit | zero wait states |
| AXI SRAM (512 KB) | about 1.9 GB/s (240 MHz × 64-bit) | low |
| External SDRAM, 32-bit | about 400 MB/s at a 100 MHz SDCLK | high; a random access takes roughly 10 or more SDRAM cycles |
| External SDRAM, 16-bit | about 200 MB/s | high |

SDCLK is capped at about 100 MHz. The sustained rate is lower than peak because of refresh and row changes. The M7's 16 KB caches hide much of the latency for code and for CPU access to data. Streaming and DMA traffic gets less help, and the LTDC display controller reads framebuffer memory directly.

#### Compared with flash

- **Internal flash:** the H745 has 2 MB, read through a wide bus with a few wait states. The M7 instruction cache hides most of that.
- **External flash on QUADSPI:** it is memory-mapped at 0x90000000 and you can execute code from it. It runs at up to about 133 MHz.
  - Single flash, 4 data lines: about 66 MB/s in SDR mode. DDR mode gives roughly twice that.
  - Dual-flash mode, 8 data lines: about 133 MB/s in SDR mode, and more in DDR.
  - External flash is slower than SDRAM, and much slower than internal flash on a cache miss.

Which flash does the Smoothieboard v2 have? I believe it uses only the internal 2 MB. If so, internal flash beats external QSPI on speed, and external QSPI is better for bulk assets such as images, fonts and a filesystem.

#### Both together, plus a display

The H745 has **LTDC** (display controller), **DMA2D** (Chrom-ART) and a JPEG codec. They work with this setup:

- **Framebuffer in SDRAM:** the LTDC reads it continuously. 800×480 at 16 bpp and 60 Hz is about 46 MB/s. 1024×600 at 32 bpp and 60 Hz is about 147 MB/s. That's a large share of a 16-bit SDRAM's bandwidth and a smaller share of a 32-bit one.
- **Bulk assets in QSPI flash**, read by memory mapping.
- **Hot code and small buffers in TCM or AXI SRAM.**

The pin count is the real constraint:

- A 32-bit SDRAM interface uses about 55–60 pins.
- RGB888 LTDC uses 24 data pins plus sync and clock.
- QSPI uses 6 pins, or 10 in dual mode.

A 32-bit SDRAM plus 24-bit LTDC combination realistically needs the 208-pin or TFBGA240 package. A 176-pin part fits a 16-bit SDRAM with RGB565 or RGB666. Some FMC and LTDC functions share pins, so the pin muxing needs checking against the exact package. Also check which package the Smoothieboard v2 uses before you copy anything from it.

#### If bandwidth is the main goal

A display project that needs a lot of fast external RAM may hit the SDRAM bandwidth limit. The H7R/S, or the H723/H735, add OctoSPI HyperRAM or PSRAM, which is faster than SDR SDRAM. Staying on the same MCU as the Smoothieboard v2 rules those out.

I can check these numbers against the H745 datasheet and reference manual, and look up the package and pin conflicts for your chosen package. Do you want that?

---

## 2. Question

> ok probably stupid idea, but old PC bars of ram of sizes like 128 or 256MB go for like a few dollars now adays, being outdated, could we make a board wit hthe h7454 that has a socket for that type of ram stick, and be able to communicate with it/use it ? or is that just impossible ?

### Answer

It's not stupid, and it's possible for one specific kind of stick. It works on old **SDR** memory (single data rate, the PC66/PC100/PC133 generation). It does not work on any DDR memory.

#### What works and what doesn't

- **Works: PC100/PC133 SDRAM.** These are the 168-pin DIMMs (full-size sticks) and the 144-pin SO-DIMMs (laptop size). They are plain SDR SDRAM chips on a small board, which is the type the H745's FMC memory controller drives.
- **Doesn't work: DDR, DDR2, DDR3 and later.** The H745 has no controller for them, and their speeds and voltages are far beyond what a microcontroller can handle.
- **Look for:** unbuffered and non-registered, 3.3 V, 128 or 256 MB. Avoid "registered" modules, which have extra buffer chips. Avoid ECC modules as well unless you don't mind leaving their extra data lines unused.

#### The catches

1. **Width mismatch.** A DIMM or SO-DIMM is 64 bits wide, and the FMC is at most 32 bits wide. You can wire only the lower 32 data lines and let the other chips on the stick answer into unconnected pins. So a 256 MB stick gives you about **128 MB** usable. The 4 byte-mask lines then only cover those 32 bits.
2. **Signal quality.** A socket adds connector and trace stubs, and a stick has several chips loading each line. At a 100 MHz clock this is usually manageable with good layout. It needs series resistors and length matching, and it's less forgiving than a few soldered chips next to the MCU. The stick has four clock pins, and you drive one and handle the others as the module's spec says.
3. **Voltage and speed.** The stick runs at 3.3 V, so the FMC I/O has to run at 3.3 V as well. Check the datasheet for the maximum SDRAM clock at that voltage. It may be a little under 100 MHz.
4. **Configuration.** The stick has a small configuration EEPROM, called SPD, that reports its row/column/bank layout. You can read it over I²C, or just hard-code the SDRAM timings for a known module.
5. **Size.** A 168-pin socket plus a 13 cm stick is large. A 144-pin SO-DIMM socket is about half that.

#### Is it worth it?

The speed is the same as soldered SDRAM, about 100 MHz. The sockets are the only real gain, and they have costs:

- A single new 64 MB chip (512 Mbit, 16-bit wide) costs about $3–6 and solders next to the MCU. Two of them make a native 32-bit 128 MB bus with no wasted chips. (Corrected in section 3: new 512 Mbit chips cost more than this.)
- Used SDR sticks are cheap, but their quality and compatibility vary.
- The socket is more expensive and bulkier than two chips, and it makes the layout harder.

I'd only use a socket if you want a user-swappable or upgradeable memory, or want to use up stock. For a product or a clean prototype, soldered chips are simpler and more reliable. For an experimental board where you want to try different memory sizes, a 144-pin SO-DIMM socket is a reasonable choice. It is also still small enough to fit next to the display connector.

---

## 3. Question

> what's the cost of those ram bars second hand, and what's the cost of equivalent chip I'd solder on my project if I didn't re-use old hardware but used new stuff

### Answer

Short answer: the used sticks are cheaper, but only by a little, and new chips cost more than I guessed earlier. The numbers below are asking prices from search snippets of unknown date. Check the live listings before you decide.

#### Used SDR memory sticks (PC133, 256 MB, 168-pin DIMM)

- **Typical price:** about **$5–20**, plus **$5–7 shipping** on most listings. Examples: [one used listing at $5.99](https://www.ebay.com/itm/156618323221) and [a 3-stick lot at about $30](https://www.ebay.com/b/Computer-Memory-PC-133-Bus-Speed-256-MB-Capacity-per-Module-with-3-Modules-and-168-Pins/170083/bn_72507371).
- **Odd listings:** outliers run to about £35 and C$103 for specific modules, so don't take those as typical.
- **What you get:** 256 MB per stick, but only about 128 MB is usable on a 32-bit bus. Some sticks are "low density" 16-chip modules, which can be less compatible.
- **Not covered:** I didn't price the 144-pin SO-DIMMs.

#### New chips to solder

The part I suggested earlier is a 512 Mbit chip organised as 32M×16, in a TSOP II package. I found two such chips:

- **ISSI IS42S16320F-7TLI** (143 MHz): [$13.21 for one at DigiKey, $10.63 at 540 units](https://azcus.digikey.com/en/products/detail/issi-integrated-silicon-solution-inc/IS42S16320F-7TLI/5319814), and [$13.39 at LCSC, $10.04 at 100 units](https://lcsc.com/product-detail/image/IS42S16320F-7TLI_C1348819.html).
- **Alliance AS4C32M16SB-7TCN** (143 MHz): [on DigiKey](https://www.digikey.com/en/products/detail/alliance-memory-inc/AS4C32M16SB-7TCN/6589201) with no price in the snippet. [Mouser India lists it at ₹2,025.73](https://www.mouser.in/en/c/embedded-solutions/memory-data-storage/memory-ics/dram/?pg=29), which is roughly $24. That conversion is my estimate.

A 32-bit bus needs **two chips**, which gives 128 MB. That costs about **$20–27 for one board**, and about $16–20 each in volume. My earlier "$3–6 per chip" figure was too low. That price is only for cheaper, smaller or older parts, such as 256 Mbit chips.

#### Comparison for 128 MB on a 32-bit bus

| | Used DIMM | New chips |
|---|---|---|
| Memory | about $5–20 | about $20–27 for two chips |
| Shipping and other | about $5–7 | usually included with the order |
| Socket | extra, 168-pin DIMM or 144-pin SO-DIMM | none |
| Usable capacity | about 128 MB out of 256 MB | 128 MB |
| Quality | unknown, used | new and traceable |

A socket plus a used stick costs about the same as soldering two new chips. If you want to save money, smaller chips are the better route. If you want a socket, use it for flexibility rather than savings. If you only need 32–64 MB, two 256 Mbit chips (or one 32-bit-wide chip) would be considerably cheaper than the 512 Mbit parts above.

Sources:
- [eBay: 256MB PC133 168-pin DIMM](https://www.ebay.com/itm/156618323221)
- [eBay: 3-module 256MB PC133 lot](https://www.ebay.com/b/Computer-Memory-PC-133-Bus-Speed-256-MB-Capacity-per-Module-with-3-Modules-and-168-Pins/170083/bn_72507371)
- [DigiKey: IS42S16320F-7TLI](https://azcus.digikey.com/en/products/detail/issi-integrated-silicon-solution-inc/IS42S16320F-7TLI/5319814)
- [LCSC: IS42S16320F-7TLI](https://lcsc.com/product-detail/image/IS42S16320F-7TLI_C1348819.html)
- [DigiKey: AS4C32M16SB-7TCN](https://www.digikey.com/en/products/detail/alliance-memory-inc/AS4C32M16SB-7TCN/6589201)
- [Mouser India: SDRAM listing](https://www.mouser.in/en/c/embedded-solutions/memory-data-storage/memory-ics/dram/?pg=29)

---

## 4. Question

> can you find bulk sellers of the second hand sticks, like people selling 50 or even more sticks and at what price ?

### Answer

I didn't find a real bulk seller with a published price. The searches turned up one 95-stick lot and several lots of 10–20 sticks.

#### What I found

| Lot | Price | Per stick | Notes |
|---|---|---|---|
| [95 sticks, mixed 64 and 128 MB PC100](https://ubbcentral.com/store/item/Lot-64MB-128MB-PC100-168-PIN-DIMM-SDRAM-MEMORY-MODULES-95-TOTAL_166782065183.html) | not shown in the snippet | unknown | the only 50+ lot, and it is PC100 rather than PC133. Open the listing for the price |
| [10 Micron 256 MB PC133, non-ECC](https://www.ebay.com/itm/156723381923) | $195 | about $19.50 | the right kind of stick, but not cheaper than single listings |
| 20 SMART Modular 128 MB, ECC registered | $68.95 | about $3.45 | cheap, but registered ECC (see below) |
| 3 Samsung 128 MB, ECC registered | $33.78 plus $5.29 shipping | about $11 | registered ECC |
| [6 mixed 32/64/128 MB, PC100 and PC133](https://www.ebay.com/itm/156730574682) | $19.99 | about $3.30 | small and mixed |

Single used sticks are also listed at about $6–15, such as [a 128 MB PC100 at $9.49](https://ubbthreads.com/store/item/K-Byte-128MB-SDRAM-16x64-PC-100-168-pin-used-_285471768523.html).

#### What I couldn't find

Searches for 100-piece wholesale prices found no per-unit rates. One vendor, [directmacro.com](https://directmacro.com/crucial-ct32m64s4d7e.html), asks you to request a bulk quote, and its single-stick price is high ($166.60 for a Crucial 256 MB stick). To find real bulk prices, you would have to contact surplus, recycler or e-waste sellers, or message eBay sellers for quantity quotes.

#### What to check before buying a lot

- **Registered ECC sticks are the wrong type.** The cheapest lots are server memory, which has extra buffer chips and is awkward to use with the FMC. You want unbuffered, non-ECC sticks. (See section 5: for harvesting chips, registered ECC sticks are fine.)
- **PC100 versus PC133:** both run fine at 100 MHz, so PC100 sticks are acceptable.
- **Chip layout:** 128 MB sticks with 8 chips are likelier to be compatible than 16-chip "low density" ones, but check the datasheet of the chips on the stick.
- **Ask whether "tested" means a memory test was run.**

#### Does bulk make sense?

For your own board, you only need a handful of sticks. Even at the lowest bulk prices of about $3–5 per stick, you'd save only about $5–15 per board compared with new chips. The saving only matters if you plan to ship many boards, and then the uneven supply and quality of used sticks becomes a bigger problem than the price.

Sources:
- [Lot of 95 PC100 DIMMs, 64/128 MB](https://ubbcentral.com/store/item/Lot-64MB-128MB-PC100-168-PIN-DIMM-SDRAM-MEMORY-MODULES-95-TOTAL_166782065183.html)
- [Lot of 10 Micron 256 MB PC133](https://www.ebay.com/itm/156723381923)
- [Lot of 6 mixed SDR modules](https://www.ebay.com/itm/156730574682)
- [K-Byte 128 MB PC100, used](https://ubbthreads.com/store/item/K-Byte-128MB-SDRAM-16x64-PC-100-168-pin-used-_285471768523.html)
- [directmacro.com Crucial 256 MB PC133](https://directmacro.com/crucial-ct32m64s4d7e.html)

---

## 5. Question

> if instead of getting sticks and putting them in a socket, we bought sticks (maybe of larger size) and unsoldered the individual ram chips, and soldered them on our board, would that work, and if so what kind of ram stick would work as the source ? and at what price and how many ram chips of what size per stick, etc etc

### Answer

Yes, it works. The chips on these sticks are standard SDR SDRAM in 54-pin TSOP-II packages, the same kind of chip you'd buy new. Removing them and soldering them to your board is routine work. A used stick is also a cheaper source of chips than buying new ones.

#### Which sticks make good donors

You want the stick's chips to give you a 32-bit bus with as few chips as possible, and every chip on the board must be the same part.

| Chip type on the stick | Chips for a 32-bit bus | Capacity per board |
|---|---|---|
| x16 chips (16 data lines each) | 2 | 64 MB with 256 Mbit chips |
| x8 chips (8 data lines each) | 4 | 128 MB with 256 Mbit chips, 64 MB with 128 Mbit chips |
| x4 chips (4 data lines each) | 8 | avoid, too many chips |

Common stick layouts:

- **256 MB PC133 stick with 8 chips of 256 Mbit, x8:** this is the most common good donor. One stick gives you **two boards' worth** (4 chips each), each with 128 MB. Marking examples are Micron MT48LC32M8, Samsung K4S560832 and Hynix HY57V560820.
- **Sticks with 4 chips of x16:** these give two chips per board, so you get **two boards' worth** from a four-chip stick as well. They are less common.
- **Sticks with 16 chips ("low density", 128 Mbit or smaller):** poor donors, because the chips are small and you need many per board.
- **512 MB sticks (8 chips of 512 Mbit, x8):** give 256 MB per board, the FMC's per-bank limit, but these sticks are rarer and pricier.

#### Registered and ECC sticks are good donors

I said earlier that registered ECC sticks are the wrong type. That applies to using the stick as a stick. For harvesting chips, those are fine, because you throw away the buffer chips and the memory chips are the same kind. An ECC stick carries a ninth chip for the check bits, which you just ignore. These are the cheapest sticks, which makes them attractive donors, such as the 20 SMART Modular 128 MB sticks at $68.95 in my last answer. Check the chips' marked capacity and width first, though, because 128 MB ECC sticks often use small 128 Mbit chips.

#### Price

- A used 256 MB stick runs about **$5–20**.
- It holds 8 data chips, so each chip costs about **$0.60–2.50**.
- One 128 MB board needs 4 chips, which is roughly **$3–10 per board**, compared with about $20–27 for two new 512 Mbit chips.

#### Practical issues

- **Chip identification:** read the part numbers on the chips (or ask the seller for photos). Confirm the width (x8 or x16), the density and the speed grade from the datasheet. PC133 and PC100 grades, such as "-75" or "-8", work at your 100 MHz clock. PC66 chips don't.
- **Desoldering:** a 54-pin TSOP has leads, with no BGA balls to redo. Use a hot-air station with a preheater, or low-melt solder alloy. It takes a few minutes per chip, and the chips usually survive if you don't overheat them. Expect a few failures and buy extras.
- **Moisture and ageing:** reflowing old chips can harm them if they have absorbed moisture. Bake them for a few hours at low temperature before soldering. Test the finished board with a memory test.
- **Matching:** use four chips from the same stick, with identical markings.
- **More chips on the board:** four x8 chips take more board area and more bus loading than two x16 chips. At 100 MHz this is fine with a careful layout.
- **Not suitable for production:** the supply, quality and traceability of used chips are unreliable, and desoldering is manual labour. For a hobby or small run it is a cheap way to get 128 MB. For a product, buy new chips.

If you want, I can also check the typical chip part numbers and datasheet timings for a few common donor sticks.

---

## 6. Question

> could we use larger size sticks/chxips, and higher speed ones, and still make them work for the lower size and speed of our board, like is "more less" ? if this is the case would this open a larger "set" of second hand stick to choose from (maybe sizes where we need only one chip, or only two chips, from each stick, and we can do like 8 or 16 boards with a single stick, reducing price, stuff like that)? investigate, and give options

### Answer

Yes to both, with limits. Faster chips work fine. Bigger chips work but rarely help. And you can't get 8–16 boards from one stick, because of how the sticks are built.

#### Faster chips work at a lower clock

SDRAM chips are rated for a maximum clock, not a fixed one. A chip rated 143 or 166 MHz runs correctly at the H745's 100 MHz. You set the timings in clock cycles, and the chip's own datasheet says how many cycles it needs. Any PC100, PC133 or faster-grade SDR chip is usable. Only PC66 chips would be too slow.

Faster SDR sticks don't exist, though. PC133 is the top of the SDR generation. After that came DDR, whose chips need a DDR controller the H745 doesn't have.

#### Bigger chips are of limited use

- **Density:** a chip larger than your board needs works as long as the memory controller addresses the part of it you use. It gives you nothing extra, though, and the FMC addresses at most 256 MB per bank anyway.
- **Larger sticks:** the larger SDR sticks (512 MB and 1 GB) are rare server memory. They often use narrow x4 chips, which are poor donors because you need eight chips for 32 bits. Treat large sticks as a gamble unless you can read the chip markings first.

#### Why you can't get 8 or 16 boards per stick

The number of chips you need per board depends on the chip's data width. A 32-bit bus needs 32 data lines.

| Chip width | Chips for a 32-bit bus | Chips per stick | Boards per stick |
|---|---|---|---|
| x32 | 1 | none on sticks | n/a |
| x16 | 2 | 4 | 2 |
| x8 | 4 | 8, or 9 with ECC | 2 |
| x8, 16-chip "low density" sticks | 4 | 16 | 4 (small 64 MB boards) |

A 64-bit stick has only 4 to 18 chips, and no stick uses x32 chips. So the realistic maximum is about 2 boards per stick, or 4 for dual-rank sticks with small chips.

#### Options

**A. Salvage x8 chips, 128 MB per board.** Take 4 chips of 256 Mbit, x8, from a 256 MB stick. You get 2 boards per stick, at about $3–10 per board in chips.

**B. Run a 16-bit bus to get more boards per stick.** The FMC can run SDRAM on a 16-bit bus, which halves the peak bandwidth to about 200 MB/s. That is still enough for something like an 800×480 16 bpp display (about 46 MB/s) but not for a high-resolution 32 bpp one. Then:
- One x16 chip gives a full 16-bit bus. A 4-chip x16 stick gives **4 boards**, each with 32 MB (128 Mbit chips) or 64 MB (256 Mbit chips).
- Two x8 chips give a 16-bit bus. An 8-chip stick gives 4 boards of 64 MB.
- An 8-bit bus (one x8 chip) would give 8 boards per stick, but at about 100 MB/s it is too slow for your display.

This also uses fewer pins and a simpler layout.

**C. Salvage x32 chips from old graphics cards.** One x32 chip gives a 32-bit bus on its own. Old SDR graphics cards used them, with 4–8 chips per card, so one card could feed 4–8 boards. I couldn't price this and the supply is uncertain. Many cards use DDR or SGRAM, which differs from plain SDR, so you'd check each part number. New x32 chips cost more: a [256 Mbit IS42S32800 is about $7–10](https://www.digikey.sg/en/products/detail/issi-integrated-silicon-solution-inc/IS42S32800J-7TLI/5319862) each, and the 512 Mbit versions are much more.

**D. Buy new 256 Mbit x16 chips.** The [Winbond W9825G6KH-6](https://lcsc.com/product-detail/DDR_Winbond-Elec-W9825G6KH-6_C62246.html) (256 Mbit, x16, 166 MHz) is listed at about $1.80–5.36 each at single quantities, depending on the distributor. Two of them give a 32-bit, 64 MB bus for about **$4–10**. That's close to the cost of salvaged chips for the same 64 MB.

#### Price comparison

| Option | Memory | Approx. chip cost per board |
|---|---|---|
| A. Salvage 4 × 256 Mbit x8 | 128 MB, 32-bit | $3–10 |
| B. Salvage 1 × x16, 16-bit | 32–64 MB, half bandwidth | $1–3 |
| C. Graphics-card x32 chip | 16–32 MB, 32-bit | unknown, probably $1–3 |
| D. New 2 × 256 Mbit x16 | 64 MB, 32-bit | $4–10 |
| New 2 × 512 Mbit x16 | 128 MB, 32-bit | about $20–27 |

#### Recommendation

- Salvaged chips make sense only for 128 MB at full speed, where option A saves about $15 per board against new chips.
- For 64 MB or less, new W9825G6 chips cost almost the same and carry no risk of damaged or unknown parts.
- Option B is the cheapest per board, but it halves the bandwidth.
- Buying a stick and removing its chips by hand takes time, and the money saved is a few dollars per board. It only pays off if you build many boards.

Sources:
- [Winbond W9825G6KH-6 on LCSC](https://lcsc.com/product-detail/DDR_Winbond-Elec-W9825G6KH-6_C62246.html)
- [W9825G6KH-6 on DigiKey](https://www.digikey.ie/en/products/detail/winbond-electronics/W9825G6KH-6/5001919)
- [IS42S32800J-7TLI on DigiKey](https://www.digikey.sg/en/products/detail/issi-integrated-silicon-solution-inc/IS42S32800J-7TLI/5319862)
- [IS42S32800 datasheet on LCSC](https://www.lcsc.com/datasheet/lcsc_datasheet_2206131630_ISSI-Integrated-Silicon-Solution-IS42S32800J-7TLI_C3033371.pdf)

---

## 7. Question

> search the internet for any chinese (or other) company that would sell these old ram chips at low prices, refurbished/second-hand, just the chips themselves, already extracted, in a size/format that would work for our project, try to find several sellers, and give me their pricings, MOQ, and other information. search in depth, don't give up after just a while, but look quite a bait

### Answer

I found no seller of already-extracted, second-hand SDRAM chips, after about a dozen searches in English and Chinese. The search results were thin, so a niche seller may exist that I couldn't surface. What I did find undercuts the idea: new chips from Chinese sellers cost about as little as pulled ones would, so there is little to save by buying used.

#### Where I looked

- **eBay:** searched for "pulled", "used" and "desoldered" SDRAM chips. Every loose-chip listing was new, such as [5 new K4S560832D-TC75 chips for $25](https://www.ebay.com/itm/5-Pieces-K4S560832D-TC75-DRAM-Chip-SDRAM-256Mbit-32Mx8-3-3V-54-Pin-TSOP-II-/292043525002) and [8 Samsung K4S561632B chips described as new old stock, open box](https://www.ebay.com/itm/331256434471). The used items were whole sticks, not chips.
- **Alibaba and AliExpress:** the TSOP54 SDRAM listings are all described as new or original. None says "pulled" or "disassembled".
- **1688 (Alibaba's Chinese wholesale site):** searched for 拆机 (pulled/disassembled) and 内存颗粒 (memory chips). Results were new parts, or stale pages that are years old.
- **Scrap RAM sellers:** these sell whole sticks by weight for gold recovery (e.g. [$1.20–6.50 per kg, 50–500 kg minimum](https://electronics.alibaba.com/supplier/scrap-computer-ram-for-reuse-wholesaler)). Nobody sells the chips alone.
- **Chip recyclers:** companies such as Shenzhen Mingjiada [buy surplus chips](http://en.hkmjd.com/news/show-39250.html) rather than sell pulled ones. A report says Huaqiangbei market traders do pull DRAM from phone boards, but no SDRAM listings from them were found.

#### Best prices found, all new

| Seller | Part | Price | MOQ |
|---|---|---|---|
| [Shenzhen Xinda Microelectronics (Alibaba)](https://www.alibaba.com/product-detail/W9825-Ic-Sdram-256mbit-166Mhz-54Tsop-1600100455355.html) | W9825G6KH-6, 256 Mbit x16 | $0.88 each, $0.75 at 1,000+ | 1 |
| [Shenzhen Yixinwei Technology (Alibaba)](https://www.alibaba.com/product-detail/High-Quality-Electronic-Components-TSOP54-IC_60599939551.html) | W9825G6KH-6 | $0.99 each | 1 |
| [Shenzhen Jin Da Peng (Made-in-China)](https://jdp-ic.en.made-in-china.com/product/RwdGuMKOyohz/China-Integrated-Circuits-ICs-256MB-Parallel-54-Tsop-II-Sdram-Memory-IC-W9825g6kh-6.html) | W9825G6KH-6 | $1.00–1.50 | 1 |
| [Novatech (Made-in-China)](https://novatech.en.made-in-china.com/product/IFYaKhWuXkcG/China-Original-W9825g6kh-6-256MB-Parallel-166-MHz-5ns-Sdram-Memory-IC-W9825g6.html) | W9825G6KH-6 | $0.70 (listing is about 5 years old) | 108 (the page contradicts itself) |
| [1688 wholesale listings](https://www.1688.com/chanpin/-7739383235.html?from=ye&bizId=xiangcheng.1688.com&no_cache=false) | W9825G6KH-6 | ¥3.40–4.60, about $0.50–0.65 | not shown |
| [LCSC (JLCPCB's parts shop)](https://lcsc.com/product-detail/DDR_Winbond-Elec-W9825G6KH-6_C62246.html) | W9825G6KH-6 | about $1.25–2 at 100+ | tray of 108 |
| [Alliance AS4C32M16SB-7TIN (Alibaba)](https://www.alibaba.com/product-detail/AS4C32M16SB-7TIN-New-And-Original-Memory_1601019971937.html) | 512 Mbit x16 | price not shown in the snippet | not shown |

At these prices, two 256 Mbit chips for a 64 MB 32-bit bus cost **$1.50–3 for the pair**. That is cheaper than the earlier estimate of $4–10 in section 6, which came from distributor pages. Pulled chips from used sticks, at roughly $0.60–2.50 each, offer no saving over this.

#### Used-stick wholesale (the only used source)

- [128 MB PC100 168-pin, $13.92 each](https://guide.alibaba.com/shopping-guides/pc100-sdram-dimm.html) (no MOQ shown)
- [256 MB PC133, $7.80–9.80 each, MOQ 50](https://www.alibaba.com/showroom/sdram-pc-133.html)
- [512 MB PC133, $4–18 each, MOQ 100](https://www.alibaba.com/showroom/512mb-pc133-sdram.html), from a Shenzhen supplier
- [Refurbished 128 MB HP-branded, $22.87–28.59 each](https://www.alibaba.com/showroom/pc100-sdram.html), MOQ 1

It was not possible to tell which of these are used rather than new, and the listings carry no photos of the chips on the module.

#### Risks

- **Counterfeits:** the cheap "new original" listings give no proof of origin. Prices below distributor levels, like $0.70, are a warning sign. Pulled or reballed chips from phone recyclers are also a known problem. Buy a few samples first and run a memory test on a prototype.
- **Old listings:** several pages are years old. Confirm the price, stock and MOQ with the seller before ordering.

#### Recommendation

Buy new W9825G6KH-6 chips, either from LCSC for traceability or from the Shenzhen brokers for the lowest price. Used-chip sourcing doesn't pay off for this project. If you still want to try the used route, the only workable one is buying a 50-stick wholesale lot of used 256 MB sticks from Alibaba and extracting the chips yourself. That would cost $400 or more up front for chips whose condition you can't check, while 100 new chips cost about $100–150.
