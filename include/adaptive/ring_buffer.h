#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <cstddef>
#include <string>
#include <vector>

class RingBuffer{
    private:
        std::size_t start = 0;
        std::size_t count = 0;
        std::vector<std::string> data;
    public:
        RingBuffer(std::size_t);
        void push(const std::string&);
        std::size_t size() const;
        std::size_t capacity() const;
        const std::string& at(std::size_t index) const;  
        void clear();
};

#endif // RING_BUFFER_H