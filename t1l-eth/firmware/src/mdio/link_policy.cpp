// link_policy.cpp - Mdio::LinkPolicy implementation
#include "link_policy.hpp"

extern "C" {
#include <stdio.h>
}

// Log lines start with '#': mdioctl drops them, so they never corrupt a console response.

namespace Mdio {

void LinkPolicy::begin(uint32_t nowMs)
{
    // Apply unconditionally at boot: a previous run may have written ANAR and died before
    // the restart, leaving ANAR correct and the link still at 100 Mbit/s. Costs one link
    // bounce at boot.
    anarPending_    = true;
    restartPending_ = true;
    step_           = Step::Idle;
    nextPollMs_     = nowMs;
}

void LinkPolicy::tick(uint32_t nowMs)
{
    switch (step_) {
    case Step::ReadAnar:    pollReadAnar();      return;
    case Step::WriteAnar:   pollWriteAnar();     return;
    case Step::RestartAneg: pollRestart(nowMs);  return;
    case Step::Idle:        break;
    }

    // ---- pending apply, retried every tick: ANAR first, then the restart ----------
    if (anarPending_) {
        if (mdio_.write(phy_, REG_ANAR, ANAR_10_ONLY, resp_) == Master::Ok)
            step_ = Step::WriteAnar;
        return;
    }

    if (restartPending_) {
        if (mdio_.write(phy_, REG_BMCR, BMCR_RESTART_ANEG, resp_) == Master::Ok)
            step_ = Step::RestartAneg;
        return;
    }

    // ---- steady state: periodic drift check ---------------------------------------
    if ((int32_t)(nowMs - nextPollMs_) < 0) return;

    if (mdio_.read(phy_, REG_ANAR, resp_) == Master::Ok) {
        nextPollMs_ = nowMs + POLL_MS;
        step_       = Step::ReadAnar;
    }
    // Busy: the console owns the bus; retry next tick (the deadline stays in the past).
}

void LinkPolicy::pollReadAnar()
{
    if (resp_.status == Master::Pending) return;

    if (resp_.status == Master::Done) {
        noteReachable(true);

        if (resp_.value != ANAR_10_ONLY) {
            // The PHY lost its configuration (reset, power cycle, late boot): arm both writes.
            printf("# policy: phy %u anar 0x%04X -> 0x%04X, restarting aneg\r\n",
                   phy_, resp_.value, ANAR_10_ONLY);
            anarPending_    = true;
            restartPending_ = true;
        }
    } else {
        // noresp/timeout: PHY absent or in reset; the next poll will catch it.
        noteReachable(false);
    }

    resp_.clear();
    step_ = Step::Idle;
}

void LinkPolicy::pollWriteAnar()
{
    if (resp_.status == Master::Pending) return;

    // Clear only anarPending_: once ANAR changed, the restart is owed whatever happens.
    if (resp_.status == Master::Done) anarPending_ = false;

    resp_.clear();
    step_ = Step::Idle;
}

void LinkPolicy::pollRestart(uint32_t nowMs)
{
    if (resp_.status == Master::Pending) return;

    if (resp_.status == Master::Done) {
        restartPending_ = false;
        // Quiet window while the link renegotiates.
        nextPollMs_ = nowMs + SETTLE_MS;
        printf("# policy: phy %u pinned to 10BASE-T\r\n", phy_);
    }
    // On failure the flag stays set and tick() retries.

    resp_.clear();
    step_ = Step::Idle;
}

void LinkPolicy::noteReachable(bool reachable)
{
    if (reachable == reachable_) return;   // edges only: a missing PHY must not spam
    reachable_ = reachable;
    printf(reachable ? "# policy: phy %u responding\r\n"
                     : "# policy: phy %u not responding\r\n",
           phy_);
}

} // namespace Mdio
