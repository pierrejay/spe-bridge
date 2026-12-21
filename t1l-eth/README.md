# t1l-eth: Ethernet ↔ 10BASE-T1L media converter, 10 Mbit/s

A small media converter between a standard RJ45 Ethernet port and a 10BASE-T1L single pair (up to 1 km). The
two PHYs are wired back to back over RMII: frames go straight from one PHY to the other, with no MAC, no
switch chip and no software in the data path. A CH32X035 only watches the management bus (MDIO): it keeps the
10/100 PHY at 10 Mbit/s, the speed of the T1L side (the RMII link has no flow control), and exposes the MDIO bus
over USB for diagnostics.

![3D view](docs/render-iso.png)

| | |
|---|---|
| Size | 28 × 50 mm, 4 layers, 1.6 mm |
| Power | USB-C (VBUS 5 V) → TPS25200 current limiter → TLV75733 3.3 V regulator |
| Ethernet | RJ45 with magnetics (HR911105A), DP83825I 10/100 PHY, MDIO address 1 |
| 10BASE-T1L | 3-pin 3.81 mm terminal block (D+, D−, shield), DP83TD510E PHY, MDIO address 0, 2.4 V p-p mode |
| Data path | RMII back to back, RX_DV → TX_EN in both directions; the DP83825I supplies the 50 MHz reference clock |
| MCU | CH32X035F8U6: MDIO master (PIOC) and USB CDC console |
| Protection | PESD2ETH on the T1L lines, coupling network per TI, chassis strategy for the shield and RJ45 shell |

## Architecture

```mermaid
flowchart LR
    RJ45["RJ45 + magnetics<br/>(HR911105A)"] --- PHY1["DP83825I<br/>10/100 PHY"]
    PHY1 <-->|"RMII back to back<br/>50 MHz from DP83825I"| PHY2["DP83TD510E<br/>10BASE-T1L PHY"]
    PHY2 --- T1L["T1L terminal<br/>D+ D− SH"]
    MCU["CH32X035<br/>MDIO master"] -.->|MDIO| PHY1
    MCU -.->|MDIO| PHY2
    USB["USB-C"] --> MCU
    USB -->|"5 V → 3.3 V"| PWR["TPS25200 + TLV75733"]
```

| Top | Bottom |
|---|---|
| ![top](docs/render-top.png) | ![bottom](docs/render-bottom.png) |
| ![top layout](docs/layout-top.png) | ![bottom layout](docs/layout-bottom.png) |

Schematic: [`docs/schematic.pdf`](docs/schematic.pdf).

## Fabrication

[JLCPCB fabrication files](hardware/fab/) — Gerber export 2026-11-16 (Gerbers, BOM and CPL).

Reference stackup: **JLC04161H-7628** (4 layers, 1.6 mm, 0.21 mm prepreg). Impedance control not needed in this case.

## Firmware

USB MDIO master and 10BASE-T link policy, in C++ based on [ch32fun](https://github.com/cnlohr/ch32fun) SDK: see
[`firmware/README.md`](firmware/README.md). Run these commands from the repository root.

```sh
git submodule update --init t1l-eth/firmware/sdk/ch32fun
make -C t1l-eth/firmware
```

For the first flash, connect the board over USB and run `make -C t1l-eth/firmware flash`. If the bootloader
is not detected, unplug the board, bridge the BOOT pads TP3 and TP4 while reconnecting USB, then retry.
For later updates, `make -C t1l-eth/firmware userflash` reboots the running firmware and flashes it automatically.

## Enclosure

3D-printed case: [`mech/t1l-eth-case-assembly.step`](mech/t1l-eth-case-assembly.step), printable parts in
[`mech/stl/`](mech/stl/). Print the `*-led-window.stl` parts in white with a multi-material printer, or skip them.
The end cap holds with one M3 × 10 countersunk screw.

| RJ45 side | T1L side | Exploded |
|---|---|---|
| ![RJ45 side](docs/enclosure-rj45.png) | ![T1L side](docs/enclosure-t1l.png) | ![exploded](docs/enclosure-exploded.png) |

## Verification

Design review by calculation and simulation, within this scope of use: USB power from a PC (earthed or on
battery); T1L cable up to 1 km in one building, no power over the pair; Ethernet cable up to 100 m indoors;
0–40 °C; plastic enclosure; industrial EMC targets (IEC 61000-6-2 immunity, IEC 61000-6-4 emission).

| Check | Result |
|---|---|
| PHY straps, addresses, modes | 15 pins against the TI tables, no deviation |
| 3.3 V budget, regulator temperature | 132 mA max, +24 K on the TLV75733 |
| IR drop on 3.3 V | below 1 mV |
| Impedance on the routed geometry (7628) | pairs 100 Ω (Ethernet, T1L) and 90 Ω (USB) within ±10 %, except three short sections, accepted: return loss ≥ 43 dB |
| Routing audit (TI layout guides) | no copper between P and N, every track at its class width, ground via ≤ 2.7 mm from each signal via |
| RMII timing, back to back | setup / hold margins ≥ 1.82 / 2.02 ns |
| 50 MHz reference clock | clean edges; **duty cycle not guaranteed on paper**: the DP83825I output is specified 35–65 %, the DP83TD510E input asks 40–60 % |
| Surge on the T1L cable (±1 kV line to earth) | withstands ≥ 1.5 kV in every grounding configuration |
| ESD and common mode (shields, RJ45 shell) | 2 448 cases simulated, laminate field margin ≥ 3.79; surge on the shields at ±1 kV: margin ≥ 1.26 |
| USB hot plug | 9.4 V peak at the TPS25200 input (20 V max) |
| Component derating, JLC stock | 71 parts, one accepted deviation (D8 USB protection: 5 V standby voltage for a 5.5 V VBUS) |
| Stencil on thermal pads | 5 pads, all within the rule |

**Accepted deviation**: DP83825I output clock duty cycle tolerance on spec sheet (35-65 %) vs DP83TD510E input requirement (40-60 %)
