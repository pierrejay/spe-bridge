# duo-eth-t1s: USB ↔ 10BASE-T + 10BASE-T1S adapter and switch

The sibling of [duo-t1l-t1s](../duo-t1l-t1s/) with a classic RJ45 port in place of the 10BASE-T1L port: the
CH32V307's built-in 10BASE-T PHY drives an RJ45 with integrated magnetics. It runs
[ch32-macaron](https://github.com/pierrejay/ch32-macaron): a driverless USB CDC-NCM network adapter, or a
three-port switch between USB, Ethernet and the T1S bus, which also makes it a standalone Ethernet ↔ 10BASE-T1S
bridge when USB only powers it.

![3D view](docs/render-iso.png)

| | |
|---|---|
| Size | 42.8 × 60 mm, 4 layers, 1.6 mm |
| Power | USB-C (VBUS 5 V) → TPS25200 current limiter → TLV75733 3.3 V regulator |
| MCU | CH32V307WCU6 at 144 MHz, USB high speed, Ethernet MAC and built-in 10BASE-T PHY; 8 MHz CMOS oscillator |
| Ethernet | 10BASE-T, RJ45 with magnetics (HR911105A); series resistors R106–R109 (0 Ω fitted); shell to GND through 4.7 nF 2 kV ∥ 1 MΩ |
| 10BASE-T1S | NCN26010 MAC-PHY over SPI (18 MHz), 25 MHz crystal, 2-pin 3.81 mm terminal; bus termination switched by a latching relay (G6K, DRV8210 driver) |
| Debug | SWD and UART pads on the bottom side |

## Architecture

```mermaid
flowchart LR
    USB["USB-C<br/>CDC-NCM + CDC-ACM"] --- MCU["CH32V307<br/>MAC + 10BASE-T PHY + USB HS"]
    MCU --- RJ45["RJ45 + magnetics<br/>(HR911105A)"]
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

[ch32-macaron](https://github.com/pierrejay/ch32-macaron), switch build `switch-10base-t-t1s` (USB + 10BASE-T + 10BASE-T1S).
Details in its README.

```sh
git clone https://github.com/pierrejay/ch32-macaron && cd ch32-macaron
cargo build --release --locked --features board-t1s-10base-t-wcu6,10base-t,t1s --bin switch-10base-t-t1s
```

1. **Option bytes**, once per chip (192 KiB Flash / 128 KiB RAM split). With a WCH-LinkE probe:
   ```sh
   probe-rs download --chip CH32V307WCU6_c192_r128 --binary-format bin --base-address 0x1ffff800 tools/option-bytes.bin
   ```
   Without a probe: [`tools/flash_split`](https://github.com/pierrejay/ch32-macaron/tree/main/tools/flash_split).
2. **Flash**, with the probe:
   ```sh
   probe-rs download --chip CH32V307WCU6_c192_r128 target/riscv32imfc-ch32v307/release/switch-10base-t-t1s
   probe-rs reset --chip CH32V307WCU6_c192_r128
   ```
   or over USB: hold DFU while plugging the board in, then
   ```sh
   rust-objcopy -O binary target/riscv32imfc-ch32v307/release/switch-10base-t-t1s switch-10base-t-t1s.bin
   wchisp flash switch-10base-t-t1s.bin
   ```
3. **Control** with `spenetctl` (`cli/spenetctl/` in ch32-macaron): `spenetctl status`.

### Standalone bridge, powered by USB only

With the switch build (`switch-10base-t-t1s`), the board can bridge Ethernet and T1S on its own, with no computer
attached: any USB supply powers it. The default switch mode, `isolated`, keeps the two links apart, so switch it to `transparent`
once, from a computer:

```sh
spenetctl switch mode transparent
spenetctl config save
```

The mode is stored in the board's settings (saved automatically a few seconds after a change; `config save` does
it at once) and survives power cycles. Then unplug the computer and power the board from a USB supply.

## Verification

Design review by calculation and simulation, within this scope of use: USB power from a PC (earthed desktop or
laptop) or a USB power supply, USB cable up to 3 m; Ethernet cable up to 100 m indoors; T1S bus up to 25 m;
0–40 °C; plastic enclosure by default; industrial EMC targets (IEC 61000-6-2, IEC 61000-6-4 / CISPR 32 class A).

| Check | Result |
|---|---|
| Configuration, ERC, DRC | 20 pins against the datasheets and the WCH reference design, no deviation |
| Impedance of the pairs (7628) | within ±10 % except short sections at the RJ45 pins, the USB-C fan-out and the intended no-plane T1S zone; return loss ≥ 34.8 dB |
| Routing audit | no copper between P and N, every track at its class width |
| SPI timing to the NCN26010 (18 MHz) | MISO setup margin 0.76 ns |
| NCN26010 crystal | 92.6 ppm of the 100 ppm budget, 79 µW drive |
| Ethernet port: surge, bursts, ESD | at 4 kV, 1.81 A into an MCU pin for a 2.67 A screening limit; R106–R109 can go to 10–33 Ω for margin at 8 kV |
| RJ45 shell clearance | ≥ 0.5 mm to every other net |
| ESD and bursts on the T1S port (4 kV contact, 1 kV) | 30.1 V at the PHY (32 V), 66 V on the common-mode choke |
| T1S node capacitance | 11.57 pF of the 15 pF allowed |
| T1S port symmetry, conducted common mode | mode conversion ≥ 46.2 dB, margin 46.7 dB to class A |
| USB hot plug | 9.05 V peak at the TPS25200 input (20 V max) |
| Component derating, JLC stock | 54 parts, one accepted deviation (D8 USB protection: 5 V standby voltage for a 5.5 V VBUS) |

**Not guaranteed**:
- 3.3 V regulator max temperature (the current of the built-in 10BASE-T PHY is not published)
- Common-mode current on the Ethernet cable (radiated emission)
