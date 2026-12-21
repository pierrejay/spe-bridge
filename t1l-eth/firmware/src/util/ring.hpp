// ring.hpp - single-producer / single-consumer ring buffer.
//
// Lock-free for SPSC: the producer writes only head_, the consumer only tail_, so one side
// may run in an ISR without masking interrupts (32-bit stores are atomic on RV32).
// Free-running indices; power-of-two capacities index with a mask.
#pragma once

#include <stdint.h>
#include <stddef.h>

template <uint32_t Capacity, typename T = uint8_t>
class Ring
{
    static_assert(Capacity > 0, "Capacity must not be zero");
    static_assert(Capacity <= 0x80000000u, "Capacity must be <= 2^31");

public:
    void clear() { head_ = 0; tail_ = 0; }

    uint32_t size() const { return head_ - tail_; }       // items available to read
    uint32_t free() const { return Capacity - size(); }   // items available to write

    // Producer side: copy up to `len` items in, returns the number accepted.
    __attribute__((always_inline)) uint32_t push(const T* src, uint32_t len)
    {
        uint32_t n = free();
        if (len < n) n = len;
        return copyIn(src, n);
    }

    bool push(const T& item)
    {
        return push(&item, 1) == 1;
    }

    // Consumer side: oldest item, valid only when size() > 0.
    const T& front() const { return buf_[index(tail_)]; }

    // Consumer side: copy up to `len` items out, returns the number read.
    uint32_t pop(T* dst, uint32_t len)
    {
        uint32_t n = size();
        if (len < n) n = len;
        uint32_t t = tail_;            // cache the volatile once (see push)
        for (uint32_t i = 0; i < n; i++)
        {
            dst[i] = buf_[index(t + i)];
        }
        tail_ = t + n;
        return n;
    }

    bool pop(T* item)
    {
        return pop(item, 1) == 1;
    }

private:
    __attribute__((always_inline)) uint32_t copyIn(const T* src, uint32_t n)
    {
        uint32_t h = head_;            // cache the volatile once: it only advances after the
                                       // loop, so the consumer still sees data appear atomically
                                       // at head_=h+n - but we save n volatile reloads.
        for (uint32_t i = 0; i < n; i++)
        {
            buf_[index(h + i)] = src[i];
        }
        head_ = h + n;
        return n;
    }

    static uint32_t index(uint32_t pos)
    {
        if constexpr ((Capacity & (Capacity - 1)) == 0)
        {
            return pos & (Capacity - 1);
        }
        else
        {
            return pos % Capacity;
        }
    }

    volatile uint32_t head_ = 0;   // written by producer only
    volatile uint32_t tail_ = 0;   // written by consumer only
    T                 buf_[Capacity];
}; // class Ring
