#include "adaptive/ring_buffer.h"

#include <stdexcept>

RingBuffer::RingBuffer(std::size_t capacity) : data(capacity) {
    if (capacity == 0) {
        throw std::invalid_argument("RingBuffer capacity must be > 0");
    }
}
