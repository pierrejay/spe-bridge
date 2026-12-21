# pioc/ - the MDIO master blob + its toolchain

The PIOC (WCH "eMCU", a RISC8B coprocessor inside the CH32X035) runs a tiny program we
write in its own assembly. It has 2 bidirectional IO pins (IO0=PC18, IO1=PC19), a 33-byte
data-register file shared with the CPU (`SFR_DATA_REG0..31`, host-readable while it runs),
edge-wait (`WAITB`) and bit instructions. This folder isolates that flow so the firmware
just `#include`s a generated C blob.

One blob lives here: **`mdio_master`** - it generates MDC, drives/samples MDIO and handles
the Clause-22 read turnaround. Driven by `Mdio::Master` in `../src/mdio/`.

## Assembling the blob

`assemble.py` is the assembler. It reads a PIOC `.ASM` file and outputs the C header
that the firmware includes. The `_inc.h` file is not magic: it is just the assembled
program as 16-bit instruction words, stored as little-endian byte pairs in a C array.

The WCH assembler is Windows-only, so this repo keeps a tiny native assembler instead:

```
python3 assemble.py                          # assemble mdio_master.ASM and check the committed header
python3 assemble.py mdio_master.ASM --write  # (re)generate mdio_master_inc.h
```

By default it does **not** rewrite files: it assembles the `.ASM` in memory and compares
the result with the committed `_inc.h`. `MATCH` simply means "the checked-in generated
header matches the source". Use `--write` when you actually want to regenerate the header.

Scope: the opcode table only contains the instructions we use here and whose encodings
are known. If you use a new mnemonic, `assemble.py` fails instead of guessing.

**New instruction?** Assemble it once with the vendor tool (`build.bat` →
`WASM53B.EXE`), read the real `C=xxxx` encoding from the generated `.LST`, add it to
`assemble.py`'s `ENC` table, and from then on the native assembler can handle it.

Tools come from `…/ch32x035/EVT/EXAM/PIOC/Tool_Manual/Tool/`; the manuals
(`PIOC-EN.pdf`, `CHRISC8B-EN.pdf`) and worked examples (UART/IIC/NEC/1-Wire) are
in the same EVT tree. The active-master mechanics (drive + read a bidirectional line,
the read/write turnaround) follow the WCH **`PIOC_IIC`** example; MDIO is *simpler* -
a fixed 64-bit frame, no start/stop, no per-byte ACK.

**Validated on silicon (LAN8720), Clause-22 complete:** `read 1/2=0x0007 1/3=0xC0F1
1/1=0x7809`, `write`+readback reg4, `!print` (full 32-reg dump), empty addr → `err noresp`.

## Mechanism - bit-bang MDC, fall-first cycles

- **Clock**: MDC (IO0/PC18) is toggled by hand via `BS`/`BC SFR_PORT_IO,SB_PORT_OUT0`. MDC idles
  HIGH; each bit is one cycle, *fall-first* (`BC` falling → set/sample → `BS` rising), so a
  transaction emits **exactly 64 clocks, byte-aligned** at a witness. Half-period = a NOP delay
  (`HALF`, CLK_10 idiom) → **~1.10 MHz** measured; NOP/BS/BC/BP2F = 1 eMCU cycle, CALL/RET = 2 @48 MHz.
- **Drive a bit** (MDIO out): `BP2F BO_PORT_OUT1,b` just after the falling edge (MDIO-standard:
  change on falling, PHY samples at rising).
- **Sample a bit** (MDIO in): `BG2F BI_PORT_IN1,b` late in the low phase (after falling, settled).
- **Turnaround** = `BC`/`BS SFR_PORT_DIR,SB_PORT_DIR1` (IO1 input/output) at the TA field.

MDC has no minimum clock and the tightest maximum is the DP83TD510E's 1.75 MHz, so a slow clock always works; the
half-period (NOP count in `HALF`) is the only tunable. ~14-15 NOPs would target exactly 1.00 MHz.

## Clause-22 frame (post-preamble = exactly 4 bytes / 32 bits)

`ST(2) OP(2) PHYAD(5) REGAD(5) TA(2) DATA(16)` = 32 bits. The CPU packs it MSB-first into 4 data
regs; the blob drives 32 preamble 1s, then shifts the 4 bytes with `BP2F`:

- **write**: drive all 32 bits (TA = `10`, data driven).
- **read**: drive bits 0..13 (ST·OP·PHYAD·REGAD); at the TA field flip IO1 to input; **sample the
  PHY's TA0 — if it is 1 (not pulled low) no PHY answered → set the no-resp status bit** (otherwise
  you'd silently return 0xFFFF); then `BG2F` the 16 data bits.

**The blob is Clause-22 only.** MMD (Clause-45-style) access is built *on top* of it, CPU-side:
`Mdio::Master` runs the standard REGCR/ADDAR indirect sequence as 4 chained C22 transactions.
The blob never sees the difference.

## Mailbox + doorbell handshake (NO ring - one transaction in flight)

Strictly synchronous, so two fixed mailboxes, not a FIFO. Lock-free by the publish-after rule
(the host writes the request, rings a doorbell; the blob publishes the result, then the status
last). Data-reg map:

| reg | dir | meaning |
|---|---|---|
| `DATA_REG0/1` | — | unused (bit-bang MDC; no TMR0 params) |
| `DATA_REG2..5` | host→blob | the 4 frame bytes (ST..DATA, MSB-first) |
| `DATA_REG6` | host→blob | CTRL: bit0 op (1=read), bit7 GO (doorbell) |
| `DATA_REG7` | blob→host | STATUS: 0 busy, 1 ok, 0x80 no-resp (host polls; written LAST) |
| `DATA_REG8/9` | blob→host | read DATA[15:8]/[7:0] |

Each single data-reg write is atomic w.r.t. the host, and publishing STATUS *after* the result
means a host that sees a non-zero STATUS knows `RES_H/RES_L` are stable.

CPU side mirrors `PIOC_IIC/User/main.c`: `memcpy` blob → `PIOC_SRAM_BASE`, `RB_MST_RESET` →
`RB_MST_IO_EN0|1` → `RB_MST_CLK_GATE`; data regs are memory-mapped. The polling is
**asynchronous**: `Master::startTransaction()` rings the doorbell and returns, `Master::tick()`
polls STATUS from the main loop, so the firmware never blocks on the bus.

## PIOC timing facts (reference)

Measured on silicon; they apply to any PIOC timing work:

- **PIOC clock = 48 MHz** (the datasheet max is the actual free-running clock). The
  "~12 MHz" you'd deduce from MDIO throughput is misleading: there the `WAITB`s
  synchronize on MDC, so that measures synchronized throughput, not the clock.
- **`BCTC` takes 2 cycles** (it samples IO into the carry flag - the "almost" in the
  andelf/pioc "single cycle (almost)"); **`MOV`/`RCL`/`INC`/`JMP` = 1 cycle**, `CALL`/`RET` = 2.
- **Sample at mid-bit, not on a clock edge**: sampling right at the edge is a fixed
  delay that drifts into the data transition at low clock rates (a deterministic 1-bit
  error). Sampling after the falling edge (~mid-bit) is robust across rate and phase.
- **A `BCTC` right after `WAITB` reads a stale state** — calibrate by building a few blobs
  with the bit-pad ±2 and testing each, not with a freq-meter blob.

**Indirect-addressing facts** (unused by this blob, kept for reference): `MOVIA k` sets
`SFR_INDIR_ADDR2`; `MOVA SFR_INDIR_PORT2` stores A then **auto-increments the pointer by 1**
(group 2 only); there's **no hardware ring-wrap**; the host **cannot** read the pointer.

## Explored & dropped

- **TMR0-generated MDC** (blob rides the clock with `WAITB` edge-waits): worked end-to-end, but
  the timer start-up phase wasn't deterministic, so the emitted frame drifted past 32 preamble
  bits. Bit-banging the clock makes it an exact 64.
