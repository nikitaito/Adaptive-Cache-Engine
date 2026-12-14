#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <cstddef>
#include <vector>

class Ring_buffer{
    private:
        std::size_t cap;
        std::vector<std :: string> Arr;
    public:
        Ring_buffer(std::size_t);
        void push(std :: string);
        std::string pop();
        std::string at();
        void clear();
};

#endif // RING_BUFFER_H
