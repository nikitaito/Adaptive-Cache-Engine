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
        std::size_t size() const;
        std::size_t capacity() const;
        std::string at(std::size_t) const; 
        void clear();
};

#endif // RING_BUFFER_H
