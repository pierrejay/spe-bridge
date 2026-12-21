// usb_cdc.hpp - USB-CDC (ACM) device on the CH32X035 USBFS, polled from the main loop.
//
//     available() / read()    bytes from the host (bulk OUT)
//     write()                 bytes to the host (bulk IN)
//     tick(nowMs)             control transfers, TX flush, OUT flow control
//
// Watch out: USBFS_IRQn stays disabled, everything runs in tick(). The global instance
// has default member initializers: ch32fun must run constructors (-DCPLUSPLUS).
#pragma once

#include <stdint.h>
#include <stddef.h>
#include "ring.hpp"
#include "ch32_sdk.hpp"
#include "usb_wch_defs.hpp"

class UsbCdc
{
public:
    // Ring capacities (power of two).
    static constexpr uint32_t kRxCapacity = 1024;   // host -> device
    static constexpr uint32_t kTxCapacity = 512;    // device -> host

    void init();               // clocks, PHY, endpoints; the IRQ stays off
    void tick(uint32_t nowMs); // service USB events, flush TX, re-open OUT flow control

    // Host -> device (bulk OUT)
    uint32_t available() const { return rx_.size(); }
    uint32_t read(uint8_t* dst, uint32_t maxLen) { return rx_.pop(dst, maxLen); }

    // Device -> host (bulk IN): full packets at once, a short remainder after kPartialFlushMs.
    uint32_t write(const uint8_t* src, uint32_t len) { return tx_.push(src, len); }

    // True once per CDC session (DTR raised or bus reset), consumed on read.
    bool sessionStarted()
    {
        bool started = sessionStarted_;
        sessionStarted_ = false;
        return started;
    }

private:
    void  onIrq();                          // USB event dispatch, polled from tick()
    void  endpointInit();
    void  handleSetup();
    void  handleEp0In();
    void  handleEp0Out();
    void  busReset();
    void  armEp3(uint16_t len);             // load bulk-IN buffer and ACK
    bool  armEp3FromTx(bool allowShort);    // pop one full packet, or a short one after the timeout

    // Endpoint DMA buffers, read and written by the USBFS engine.
    alignas(4) uint8_t ep0_[64];
    alignas(4) uint8_t ep1_[64];   // interrupt IN, unused
    alignas(4) uint8_t ep2_[64];   // bulk OUT staging
    alignas(4) uint8_t ep3_[64];   // bulk IN staging

    Ring<kRxCapacity> rx_;         // produced by onIrq() (OUT), consumed by read()
    Ring<kTxCapacity> tx_;         // produced by write(), consumed by tick()

    // Pending SETUP transfer state
    const uint8_t* descr_     = nullptr;   // current descriptor read cursor
    uint16_t       setupLen_  = 0;
    uint8_t        setupReqType_ = 0;
    uint8_t        setupReqCode_ = 0;
    uint16_t       setupValue_ = 0;
    uint16_t       setupIndex_ = 0;

    // Device status
    uint8_t  devAddr_    = 0;
    uint8_t  devConfig_  = 0;
    uint8_t  sleepStatus_ = 0;

    // CDC line coding as set by the host (baud32 LE, stop, parity, data), echoed back only
    uint8_t       lcWire_[7] = { 0x00, 0xC2, 0x01, 0x00, 0x00, 0x00, 0x08 }; // 115200 8N1
    bool          dtr_ = false;
    volatile bool sessionStarted_ = false;

    // Bulk endpoint flow control
    volatile bool ep3Busy_ = false;   // a bulk-IN transfer is in flight
    bool          ep2Nak_  = false;   // OUT throttled because RX ring was full
    bool          partialPending_ = false; // TX has 1..63 B waiting for coalesce timeout
    bool          zlpOwed_ = false;        // last packet was full: end the transfer with a ZLP
    uint32_t      partialSinceMs_ = 0;
    static constexpr uint32_t kPartialFlushMs = 1; // bounded low-rate/log latency
}; // class UsbCdc
