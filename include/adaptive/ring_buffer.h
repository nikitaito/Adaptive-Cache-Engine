#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <cstddef>
#include <vector>
class Ring_buffer
{
    private:
        std::size_t cap;

    public:
        Ring_buffer(std::size_t);
};

#endif // RING_BUFFER_H
