# rk3506-spe-gw: Linux gateway, Ethernet + 10BASE-T1L + isolated RS-485

A small Linux gateway on the Rockchip RK3506G2: one 10/100 Ethernet port, one 10BASE-T1L port (up to 1 km),
one isolated RS-485 port, a USB-C port for debug, power or USB gadget use, and a 12–24 V input for cabinet
installation. Both Ethernet PHYs hang off the SoC's two RMII MACs, so Linux sees two network interfaces and can
route, bridge or diagnose between them.

![3D view](docs/render-iso.png)

| | |
|---|---|
| Size | 65 × 51 mm, 4 layers, 1.6 mm; four mounting holes, 58 × 44 mm apart |
| SoC | RK3506G2 (triple Cortex-A7; 128MB DDR3 in the package) |
| Storage | GD5F2GM7 2 Gbit SPI NAND |
| Power | 12–24 V terminal (SMAJ33CA, SS3150, LC filter with series damping, AP63205 buck to 5 V) or USB-C (TPS25200, ≥ 1.9 A), selected by a TPS2116; core rails from four TLV62569P, sequenced by chained power-good signals |
| Ethernet | CH182D 10/100 PHY on RMII0 (MDIO address 1), RJ45 with magnetics (HR911105A) |
| 10BASE-T1L | DP83TD510E on RMII1 (MDIO address 0), 3-pin 3.81 mm terminal (D+, D−, shield), PESD2ETH protection |
| RS-485 | CA-IS2092A isolated transceiver with isolated supply, 3-pin 3.81 mm terminal (A, B, isolated ground), SM712 protection |
| Expansion | 4-pin connector (FPC1): USB 2.0 host and 5 V up to 500 mA, for a stacked board (see below) |
| Other | USB-C debug port, debug UART connector, BOOT button, chassis jumper H2 (see below), status LEDs |

## Architecture

```mermaid
flowchart LR
    PWR["12–24 V terminal"] --> BUCK["AP63205<br/>→ 5 V"]
    USBC["USB-C"] --> MUX["TPS2116<br/>power mux"]
    BUCK --> MUX
    MUX --> CORE["4 × TLV62569P<br/>core rails"]
    USBC --- SOC
    SOC["RK3506G2"] <-->|RMII0| PHY0["CH182D<br/>10/100 PHY"] --- RJ45["RJ45"]
    SOC <-->|RMII1| PHY1["DP83TD510E<br/>10BASE-T1L"] --- T1L["T1L terminal"]
    SOC <-->|UART| ISO["CA-IS2092A<br/>isolated RS-485"] --- RS485["RS-485 terminal"]
    SOC <-->|SPI| NAND["SPI NAND 2 Gbit"]
    SOC <-->|"USB host (OTG1)"| EXP["Expansion connector<br/>USB + 5 V 500 mA"]
```

| Top | Bottom |
|---|---|
| ![top](docs/render-top.png) | ![bottom](docs/render-bottom.png) |
| ![top layout](docs/layout-top.png) | ![bottom layout](docs/layout-bottom.png) |

Schematic: [`docs/schematic.pdf`](docs/schematic.pdf).

## Expansion connector

FPC1, a 4-pin 1.25 mm connector, brings out the SoC's second USB port (OTG1, host mode) with a 5 V supply. It lets
a board stacked inside the enclosure add functions over USB without touching this design: I/O, CAN, a modem, a
USB hub, anything with a USB device interface.

| Pin | Signal |
|---|---|
| 1 | 5 V, switched by an AP2151 (500 mA, current limited, soft start), always on |
| 2 | USB D− (2.2 Ω series) |
| 3 | USB D+ (2.2 Ω series) |
| 4 | GND |

It is an internal connector: plug the expansion board in with the gateway powered off. It is not hot-pluggable and
has no ESD protection, unlike an external USB port.

## Chassis jumper H2

H2, the 2-pin jumper next to the CHS mounting pad, joins the board ground (GND) to the chassis ground (CGND). CGND
is the CHS mounting hole, the return of the T1L protection diodes, and, through 4.7 nF 2 kV capacitors, the RJ45
shell and the T1L cable shield. A third 4.7 nF 2 kV capacitor, C96, sits across H2 and always stays fitted.

**Keep H2 closed** in nearly every installation, plastic or metal enclosure, earthed or floating supply. ESD and
fast transients then flow to the chassis through a short, direct path: 32 V between ground and chassis for a 4 kV
discharge on an earthed metal enclosure (simulated).

**Open H2 only** when all of these hold: the gateway sits in an earthed metal enclosure, the 0 V of the 12–24 V
supply is already earthed elsewhere, and the installation forbids that double bond or a 50 Hz ground loop causes
trouble (noise, Ethernet errors). C96 then keeps the high-frequency bond: 135 V for the same 4 kV discharge.

Never remove C96: with H2 open and no capacitor, a 4 kV discharge reaches 1.8 to 2.8 kV between ground and
chassis, enough to arc through the board.

## Fabrication

[JLCPCB fabrication files](hardware/fab/) — Gerber export 2026-11-13 (Gerbers, BOM and CPL).

Stackup **JLC04161H-3313** (4 layers, 1.6 mm, 0.10 mm prepreg), ordered without impedance control.

## Software

The Linux BSP (Buildroot) is work in progress and will be published once it is stable.

## Enclosure

Two-part folded enclosure in 1 mm steel, 68.1 × 55.2 × 22.0 mm, closed by four M3 screws on the side faces, with a
DIN-rail clip on the back: [`mech/enclosure.step`](mech/enclosure.step) (the two folded parts).

| Closed | Exploded | On a DIN rail |
|---|---|---|
| ![closed](docs/enclosure-closed.png) | ![exploded](docs/enclosure-exploded.png) | ![DIN rail](docs/enclosure-din-rail.png) |

## Verification

Design review by calculation and simulation, within this scope of use: 12–24 V from a dedicated supply, cable up
to 30 m; T1L cable up to 1 km, no power over the pair; Ethernet cable up to 100 m; RS-485 with ≈ 1 kV functional
isolation; earthed metal or plastic enclosure; 0–40 °C; light industrial EMC targets (IEC 61000-6-2,
IEC 61000-6-4 or EN 55032 class A).

| Check | Result |
|---|---|
| Configuration (straps, clocks, addresses) | 10 pins against the TI and WCH tables, no deviation; MDIO addresses 0 and 1 on separate buses |
| Core rails and power-up sequence | ≥ 14 mV margin after IR drop; Rockchip reference order kept by power-good chaining |
| IR drop on the core rails | ≤ 15 mV + ≤ 2.8 mV ground return at 70 °C |
| USB / 12–24 V switchover | 5 V system ≥ 3.57 V, 3.3 V ≥ 3.26 V worst case |
| 12–24 V input (hot plug, ±1 kV / 42 Ω surge) | 33.5 V at the AP63205 (40 V max), every part within its rating |
| Impedance on the routed geometry | 90 / 100 / 50 Ω within ±10 %, no section out of tolerance over 3 mm; return loss ≥ 37 dB |
| Routing audit | no copper between P and N, every track at its class width, P/N length mismatch ≤ 3.1 mm, ground via ≤ 0.8 mm |
| SPI NAND timing | ≥ 1.59 ns write margin at 133 MHz; read at 80 MHz ≥ 2.15 ns |
| Surge on the T1L cable (±1 / ±2 kV) | 49 V on the coupling capacitors (100 V), 40 mA into the PHY (100 mA) |
| ESD on shields and enclosure | laminate field margin ≥ 4.4 at 4 kV, 3.4 at 8 kV |
| RS-485 isolation | 1.00 mm on every layer for 0.66 mm required (IEC 60664-1) |
| Connector protections | 7 connectors out of 7 with a first protection stage ≤ 9.4 mm from the pin |
| Conducted emissions on the 12–24 V input | with the input filter: +8 dB average, +21 dB quasi-peak to class A |
| USB hot plug | 9.05 V peak at the TPS25200 input (20 V max) |
| Surge on the shields (T1L, RJ45 shell) | ±1 kV: margin ≥ 1.15 |
| Component derating, JLC stock | 203 parts, no deviation, one accepted |

**Not guaranteed**:
- Max board temperature (worst-case SoC power is estimated)
- RMII timing margins (Rockchip does not publish the SoC timings)
- Crystal oscillation margins (not published)
- Common-mode currents under bursts
- Pulse rating of the input damping resistor (×1.10 margin).
