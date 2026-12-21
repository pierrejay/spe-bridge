// link_policy.hpp - keeps the 10/100 PHY at 10BASE-T.
//
// The bridge wires the 10/100 PHY to the DP83TD510E over RMII with no MAC in between:
// nothing can buffer, so a 100 Mbit/s link drops frames. The policy removes 100BASE-TX
// from ANAR and leaves autonegotiation on. Forcing 10 Mbit/s with autoneg off would make
// an autonegotiating partner fall back to half duplex (duplex mismatch on a link that
// reports up) and can disable auto-MDIX.
//
// Second client of Mdio::Master next to the USB bridge; the master serializes the two.
#pragma once

#include <stdint.h>

#include "mdio_master.hpp"

namespace Mdio {

class LinkPolicy {
public:
    LinkPolicy(Master& mdio, uint8_t phy) : mdio_(mdio), phy_(phy) {}

    void begin(uint32_t nowMs);   // arm an unconditional apply (see link_policy.cpp)
    void tick(uint32_t nowMs);    // drive the state machine; never blocks

private:
    // ---- Clause-22 registers we touch -------------------------------------------
    static constexpr uint8_t REG_BMCR = 0x00;
    static constexpr uint8_t REG_ANAR = 0x04;

    // 10BASE-T FD + HD, selector 00001. No 100BASE-TX, no PAUSE (no MAC to honour it).
    // Power-on default is 0x01E1.
    static constexpr uint16_t ANAR_10_ONLY = 0x0061;

    // Autoneg enable + restart, absolute write (speed/duplex bits are ignored with autoneg
    // on). Changing ANAR alone does nothing on an established link.
    static constexpr uint16_t BMCR_RESTART_ANEG = 0x1200;

    static constexpr uint32_t POLL_MS   = 500;   // drift check cadence
    static constexpr uint32_t SETTLE_MS = 2000;  // quiet window after a restart

    enum class Step : uint8_t {
        Idle,          // no transaction of ours in flight
        ReadAnar,      // drift check in flight
        WriteAnar,     // ANAR write in flight
        RestartAneg,   // BMCR restart in flight
    };

    void pollReadAnar();
    void pollWriteAnar();
    void pollRestart(uint32_t nowMs);
    void noteReachable(bool reachable);

    Master&  mdio_;
    uint8_t  phy_;

    // Borrowed by Master until the request completes: must outlive it (member, not temporary).
    Master::Response resp_;

    Step     step_        = Step::Idle;

    // The two writes of an apply; each flag is cleared only by its own write completing.
    bool     anarPending_    = false;
    bool     restartPending_ = false;

    bool     reachable_   = true;   // last known PHY reachability (edge-logged only)
    uint32_t nextPollMs_  = 0;
};

} // namespace Mdio
