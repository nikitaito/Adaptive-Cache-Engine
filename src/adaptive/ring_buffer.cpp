#include "adaptive/ring_buffer.h"
#include <stdexcept>

using namespace std;

RingBuffer::RingBuffer(std::size_t capacity) : data(capacity) {
    if (capacity == 0) {
        throw std::invalid_argument("RingBuffer capacity must be > 0");
    }
}

void RingBuffer::push(const std::string& value) {
    if (count < data.size()) {
        data[(start + count) % data.size()] = value;
        ++count;
    } else {
        data[start] = value;                    
        start = (start + 1) % data.size();
    }
}

std::size_t RingBuffer::size() const{
    return count;
}

std::size_t RingBuffer::capacity() const{
    return data.size();
}

const std::string& RingBuffer::at(std::size_t index) const {
    if (index >= count) {
        throw std::out_of_range("RingBuffer index is out of range!");
    }
    return data[(start + index) % data.size()];
}

void RingBuffer::clear() {
    start = 0;
    count = 0;
}



