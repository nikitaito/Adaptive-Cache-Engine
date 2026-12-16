#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <cstddef>
#include <vector>

class RingBuffer{
    private:
        std::size_t start;
        std::size_t count;
        std::vector<std::string> data;
    public:
        RingBuffer(std::size_t);
        void push(std :: string);
        std::string pop();
        std::string at();
        void clear();
};

#endif // RING_BUFFER_H
