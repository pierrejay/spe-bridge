# duo-t1l-t1s: USB ↔ 10BASE-T1L + 10BASE-T1S adapter and switch

A USB network adapter with two Single Pair Ethernet ports: one 10BASE-T1L (long reach, point to point) and one
10BASE-T1S (short multidrop bus). It runs [ch32-macaron](https://github.com/pierrejay/ch32-macaron): the host sees
a standard USB CDC-NCM network interface, no driver needed, and the board works either as a single-port bridge or
as a three-port switch between USB, T1L and T1S (isolated, transparent or monitor modes).

![3D view](docs/render-iso.png)

| | |
|---|---|
| Size | 42.8 × 60 mm, 4 layers, 1.6 mm |
| Power | USB-C (VBUS 5 V, 200 mA measured on v1.0a) → TPS25200 current limiter → TLV75733 3.3 V regulator |
| MCU | CH32V307WCU6 at 144 MHz, USB high speed, Ethernet MAC; 8 MHz CMOS oscillator |
| 10BASE-T1L | DP83TD510E over RMII (50 MHz oscillator), 3-pin 3.81 mm terminal (D+, D−, shield), PESD2ETH protection |
| 10BASE-T1S | NCN26010 MAC-PHY over SPI (18 MHz), 25 MHz crystal, 2-pin 3.81 mm terminal; bus termination switched by a latching relay (G6K, DRV8210 driver) |
| Debug | SWD and UART pads on the bottom side |

## Architecture

```mermaid
flowchart LR
    USB["USB-C<br/>CDC-NCM + CDC-ACM"] --- MCU["CH32V307<br/>MAC + USB HS"]
    MCU <-->|RMII| T1L["DP83TD510E<br/>10BASE-T1L"]
    T1L --- P1["T1L terminal"]
    MCU <-->|SPI| T1S["NCN26010<br/>10BASE-T1S MAC-PHY"]
    T1S --- P2["T1S terminal"]
    MCU -.->|relay driver| REL["T1S termination<br/>relay"]
    REL -.- P2
```

| Top | Bottom |
|---|---|
| ![top](docs/render-top.png) | ![bottom](docs/render-bottom.png) |
| ![top layout](docs/layout-top.png) | ![bottom layout](docs/layout-bottom.png) |

Schematic: [`docs/schematic.pdf`](docs/schematic.pdf).

## Fabrication

[JLCPCB fabrication files](hardware/fab/) — revision v1.0b (Gerbers, BOM and CPL).

Reference stackup: **JLC04161H-7628** (4 layers, 1.6 mm, 0.21 mm prepreg). Impedance control not needed in this case.

## Firmware

[ch32-macaron](https://github.com/pierrejay/ch32-macaron), switch build `switch-t1l-t1s` (USB + 10BASE-T1L + 10BASE-T1S).
Details in its README.

```sh
git clone https://github.com/pierrejay/ch32-macaron && cd ch32-macaron
cargo switch-t1l-t1s
```

1. **Option bytes**, once per chip (192 KiB Flash / 128 KiB RAM split). With a WCH-LinkE probe:
   ```sh
   probe-rs download --chip CH32V307WCU6_c192_r128 --binary-format bin --base-address 0x1ffff800 tools/option-bytes.bin
   ```
   Without a probe: [`tools/flash_split`](https://github.com/pierrejay/ch32-macaron/tree/main/tools/flash_split).
2. **Flash**, with the probe:
   ```sh
   probe-rs download --chip CH32V307WCU6_c192_r128 target/riscv32imfc-ch32v307/release/switch-t1l-t1s
   probe-rs reset --chip CH32V307WCU6_c192_r128
   ```
   or over USB: hold DFU while plugging the board in, then
   ```sh
   rust-objcopy -O binary target/riscv32imfc-ch32v307/release/switch-t1l-t1s switch-t1l-t1s.bin
   wchisp flash switch-t1l-t1s.bin
   ```
3. **Control** with `spenetctl` (`cli/spenetctl/` in ch32-macaron): `spenetctl status`.

### Standalone bridge, powered by USB only

With the switch build (`switch-t1l-t1s`), the board can bridge T1L and T1S on its own, with no computer
attached: any USB supply powers it. The default switch mode, `isolated`, keeps the two links apart, so switch it to `transparent`
once, from a computer:

```sh
spenetctl switch mode transparent
spenetctl config save
```

The mode is stored in the board's settings (saved automatically a few seconds after a change; `config save` does
it at once) and survives power cycles. Then unplug the computer and power the board from a USB supply.

## Enclosure

3D-printed case: [`mech/duo-t1l-t1s-case.step`](mech/duo-t1l-t1s-case.step) (body, end cap, LED windows). Print
the windows in white with a multi-material printer, or skip them. The end cap holds with two M2.5 × 12 countersunk screws.

| Terminal side | USB side | Exploded |
|---|---|---|
| ![terminal side](docs/enclosure-closed.png) | ![USB side](docs/enclosure-usb.png) | ![exploded](docs/enclosure-exploded.png) |

## Verification

The review combines calculations and simulations with RMII bench tests on v1.0a.

The design assumes a USB dongle on a PC (earthed desktop or
laptop on battery), USB cable up to 3 m; T1L cable up to 1 km in one building, no power over the pair; T1S bus up
to 25 m; 0–40 °C; plastic enclosure by default; industrial EMC targets (IEC 61000-6-2 / 61000-6-4).

| Check | Result |
|---|---|
| Configuration, clocks | 23 pins against the datasheets, no deviation; 50 MHz oscillator ±33 ppm, 45–55 % |
| 3.3 V regulator | junction 113 °C worst case (5.5 V in, 200 mA, still air, 40 °C) for 125 °C |
| IR drop on 3.3 V | below 1.2 mV |
| Impedance on the routed geometry (7628) | pairs 90 Ω (USB) and 100 Ω (T1L, T1S) within ±10 %, except six short sections kept on purpose (P/N symmetry); return loss ≥ 27 dB |
| Routing audit | no copper between P and N, every track at its class width, ground via ≤ 2.5 mm |
| RMII, PHY → MCU | Timing margins ≥ 1.75 / 2.04 ns |
| RMII, MCU → PHY | Accepted on the basis of v1.0a testing — **no frame errors over billions of frames**. WCH specifies only a 16 ns maximum. |
| SPI timing at 18 MHz | Margin ≥ 0.8 ns |
| 50 MHz clock | edge ≤ 3.88 ns, overshoot ≤ 0.03 V |
| Surge on the T1L cable (±1 kV line to earth) | withstands ≥ 2 kV |
| ESD and bursts on the T1S port (4 kV contact, 1 kV) | 66 V on the common-mode choke (125 V), 30.3 V at the PHY (32 V) |
| T1S node capacitance | 11.6 pF of the 15 pF allowed |
| T1L coupling network | 9 parts out of 9 within the TI ranges |
| Port symmetry, conducted common mode (CISPR 32 class A) | margin ≥ 28 dB (T1L), 47 dB (T1S) |
| NCN26010 crystal | 93 ppm of the 100 ppm budget, 79 µW drive |
| USB hot plug | 9.05 V peak at the TPS25200 input (20 V max) |
| ESD on shields and fixings, surge on the T1L shield | laminate field margin ≥ 2.23; ±1 kV on the shield: margin ≥ 1.35 |
| Component derating, JLC stock | 111 parts, one accepted deviation (D8 USB protection: 5 V standby voltage for a 5.5 V VBUS) |

**Not assessed**: the common-mode current on the T1L cable with a current probe (radiated emission estimate: 14 dB margin typical, 0.3 dB worst case).

For T1L cables longer than 30 m, use an earthed host. With a battery-powered laptop and the T1S bus
earthed by another node, the estimated surge withstand on a long T1L cable drops to 0.25 kV.
