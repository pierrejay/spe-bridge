# SPE Bridge

Open hardware bridges between **industrial Single Pair Ethernet** (10BASE-T1L, 10BASE-T1S), classic Ethernet and USB.

| [t1l-eth](t1l-eth/) | [duo-t1l-t1s](duo-t1l-t1s/) | [duo-eth-t1s](duo-eth-t1s/) | [rk3506-spe-gw](rk3506-spe-gw/) |
|:---:|:---:|:---:|:---:|
| [![RJ45 to T1L converter](t1l-eth/docs/render-iso.png)](t1l-eth/) | [![USB, T1L and T1S switch](duo-t1l-t1s/docs/render-iso.png)](duo-t1l-t1s/) | [![USB, RJ45 and T1S switch](duo-eth-t1s/docs/render-iso.png)](duo-eth-t1s/) | [![Linux gateway with isolated RS-485](rk3506-spe-gw/docs/render-iso.png)](rk3506-spe-gw/) |

## Boards

| Board | Function | Main parts | Size | Status |
|---|---|---|---|---|
| [**t1l-eth**](t1l-eth/) | Ethernet (RJ45) ↔ 10BASE-T1L media converter at 10 Mbit/s: two PHYs back to back over RMII | DP83825I, DP83TD510E, CH32X035 (MDIO housekeeping) | 28 × 50 mm | Rev A tested (DP83822), PCB fab WIP |
| [**duo-t1l-t1s**](duo-t1l-t1s/) | USB ↔ 10BASE-T1L + 10BASE-T1S network adapter and 3-port switch | CH32V307, DP83TD510E, NCN26010 | 42.8 × 60 mm | Tested |
| [**duo-eth-t1s**](duo-eth-t1s/) | USB ↔ 10BASE-T (RJ45) + 10BASE-T1S network adapter and 3-port switch | CH32V307 (built-in 10BASE-T PHY), NCN26010 | 42.8 × 60 mm | PCB fab WIP |
| [**rk3506-spe-gw**](rk3506-spe-gw/) | Linux gateway: Ethernet 10/100, 10BASE-T1L, isolated RS-485, USB, 12–24 V input | RK3506G2, CH182D, DP83TD510E, CA-IS2092A | 65 × 51 mm | Not yet fabricated |

See also [10base-t1l-usb-adapter](https://github.com/pierrejay/10base-t1l-usb-adapter), a USB ↔ 10BASE-T1L
dongle (LAN9500A + DP83TD510E).

## License

- **Hardware** (schematics, layouts, fabrication and mechanical files): CERN-OHL-P v2
  ([`LICENSE-CERN-OHL-P-2.0`](LICENSE-CERN-OHL-P-2.0)).
- **Software** (firmware, scripts): MIT ([`LICENSE-MIT`](LICENSE-MIT)).

Files that carry their own license notice (third-party 3D models, vendor headers, the
[ch32fun](https://github.com/cnlohr/ch32fun) submodule) keep it.
