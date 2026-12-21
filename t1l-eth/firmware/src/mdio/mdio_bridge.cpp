// mdio_bridge.cpp - USB ASCII command layer for the active MDIO master.
#include "mdio_bridge.hpp"
#include "led_blinker.hpp"
#include "usb_cdc.hpp"
#include "boot_mode.hpp"
#include "time.hpp"

extern "C" {
#include <stdio.h>
}

namespace Mdio {

const char* UsbBridge::statusErr(Master::Status status)
{
    switch (status) {
    case Master::NoResp:  return "noresp";
    case Master::Timeout: return "timeout";
    default:                  return "busy"; // unreachable: only NoResp/Timeout reach here
    }
}

void UsbBridge::blinkOk()
{
    if (led_) led_->blink(50, 50);
}

void UsbBridge::blinkBad()
{
    if (led_) led_->blink(500, 100);
}

bool UsbBridge::startRead(const Command& c)
{
    Master::Result r = c.mmdAccess
        ? mdio_.readMmd(c.phy, c.mmd, c.reg, resp_)
        : mdio_.read(c.phy, (uint8_t)c.reg, resp_);
    if (r != Master::Ok) return false;
    pending_         = true;
    activeOp_        = Op::Read;
    activePhy_       = c.phy;
    activeMmdAccess_ = c.mmdAccess;
    activeMmd_       = c.mmd;
    activeReg_       = c.reg;
    return true;
}

bool UsbBridge::startWrite(const Command& c)
{
    Master::Result r = c.mmdAccess
        ? mdio_.writeMmd(c.phy, c.mmd, c.reg, c.val, resp_)
        : mdio_.write(c.phy, (uint8_t)c.reg, c.val, resp_);
    if (r != Master::Ok) return false;
    pending_         = true;
    activeOp_        = Op::Write;
    activePhy_       = c.phy;
    activeMmdAccess_ = c.mmdAccess;
    activeMmd_       = c.mmd;
    activeReg_       = c.reg;
    return true;
}

void UsbBridge::emitActiveResponse()
{
    const char* verb = (activeOp_ == Op::Read) ? "read" : "write";
    if (resp_.status == Master::Done) {
        if (activeOp_ == Op::Read) {
            if (activeMmdAccess_)
                printf("read %u:%u/0x%04X 0x%04X\r\n", activePhy_, activeMmd_,
                       activeReg_, resp_.value);
            else
                printf("read %u/%u 0x%04X\r\n", activePhy_, activeReg_, resp_.value);
        } else {
            if (activeMmdAccess_)
                printf("write %u:%u/0x%04X ok\r\n", activePhy_, activeMmd_, activeReg_);
            else
                printf("write %u/%u ok\r\n", activePhy_, activeReg_);
        }
    } else {
        if (activeMmdAccess_)
            printf("%s %u:%u/0x%04X err %s\r\n", verb, activePhy_, activeMmd_,
                   activeReg_, statusErr(resp_.status));
        else
            printf("%s %u/%u err %s\r\n", verb, activePhy_, activeReg_,
                   statusErr(resp_.status));
    }
}

void UsbBridge::emitPrintBusy(uint8_t phy)
{
    for (uint8_t reg = 0; reg < 32; reg++)
        printf("read %u/%u err busy\r\n", phy, reg);
}

void UsbBridge::emitInvalid()
{
    printf("err invalid\r\n");
    blinkBad();
}

void UsbBridge::pollResponse()
{
    if (pending_ && resp_.status != Master::Pending) {
        bool ok = (resp_.status == Master::Done);
        if (!silent_) emitActiveResponse();   // a previous host session's request: finish quietly
        silent_  = false;
        pending_ = false;

        if (printActive_) {
            if (!ok) printAllOk_ = false;
        } else {
            if (ok) blinkOk(); else blinkBad();
        }
    }

    if (!printActive_ || pending_) return;

    if (printNextReg_ < 32) {
        Command c;
        c.valid = true;
        c.op = Op::Read;
        c.phy = printPhy_;
        c.reg = printNextReg_;
        if (startRead(c))
            printNextReg_++;
        return;
    }

    if (printAllOk_) blinkOk(); else blinkBad();
    printActive_ = false;
}

bool UsbBridge::startCommand(const Command& c)
{
    switch (c.op) {
    case Op::Read:  return startRead(c);
    case Op::Write: return startWrite(c);
    case Op::Print: {
        Command r;
        r.valid = true;
        r.op    = Op::Read;
        r.phy   = c.phy;
        r.reg   = 0;
        if (!startRead(r)) return false;
        printActive_  = true;
        printAllOk_   = true;
        printPhy_     = c.phy;
        printNextReg_ = 1;
        return true;
    }
    default:        return true;   // nothing to submit
    }
}

void UsbBridge::emitBusy(const Command& c)
{
    if (c.op == Op::Print) {
        emitPrintBusy(c.phy);
    } else {
        const char* verb = (c.op == Op::Read) ? "read" : "write";
        if (c.mmdAccess)
            printf("%s %u:%u/0x%04X err busy\r\n", verb, c.phy, c.mmd, c.reg);
        else
            printf("%s %u/%u err busy\r\n", verb, c.phy, c.reg);
    }
    blinkBad();
}

void UsbBridge::handleLine(const char* line, uint16_t len)
{
    Command c = parse(line, len);
    if (!c.valid) {
        emitInvalid();
        return;
    }

    if (c.op == Op::Bootloader) {
        // Answer first, reset later: the delay lets the CDC flush the reply and the host
        // close its read before the device drops off the bus. The main loop keeps pumping USB.
        printf("bootloader ok\r\n");
        rebootArmed_ = true;
        rebootAtMs_  = Time::millis() + 50;
        return;
    }

    if (queue_.size() == 0) headWaitSinceMs_ = Time::millis();
    if (!queue_.push(c)) emitBusy(c);   // queue full
}

// A new host session (DTR raised or bus reset) owns nothing of the previous one: drop the
// partial line, the queued commands and the rest of a !print; a request already on the bus
// completes without being answered.
void UsbBridge::checkSession()
{
    if (!usb_.sessionStarted()) return;
    resetCommandLine();
    queue_.clear();
    printActive_ = false;
    if (pending_) silent_ = true;
}

// Submit the head of the queue as soon as our previous request is done and the master is free.
void UsbBridge::pollQueue()
{
    checkSession();   // printf() pumps USB, so a session may have started since tick() began
    uint32_t now = Time::millis();
    if (queue_.size() == 0) return;
    if (pending_ || printActive_) {     // waiting on our own work, not on the bus
        headWaitSinceMs_ = now;
        return;
    }

    Command c = queue_.front();
    if (startCommand(c)) {
        blinkOk();
    } else if ((uint32_t)(now - headWaitSinceMs_) > kQueueTimeoutMs) {
        emitBusy(c);                    // bus taken for too long: give up on this one
    } else {
        return;                         // master busy: retry next tick
    }
    queue_.pop(&c);
    headWaitSinceMs_ = now;
}

void UsbBridge::pollCommand()
{
    uint8_t b = 0;
    // Stop reading while the queue is full: the bytes wait in the CDC ring (and the host is
    // NAKed once it fills), so commands are never refused for lack of room.
    while (queue_.size() < kQueueDepth && usb_.available() && usb_.read(&b, 1) == 1) {
        switch (pushCommandByte(b)) {
        case LineEvent::Ready:
            handleLine(line_, lineLen_);
            lineLen_ = 0;
            break;
        case LineEvent::Invalid:
            emitInvalid();
            break;
        case LineEvent::None:
            break;
        }
    }
}

void UsbBridge::tick()
{
    if (rebootArmed_ && (int32_t)(Time::millis() - rebootAtMs_) >= 0)
        BootMode::enterRomBootloader();
    checkSession();
    pollResponse();
    pollCommand();
    pollQueue();
}

} // namespace Mdio
