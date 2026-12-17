#ifndef ADAPTIVE_CONTROLLER_HPP
#define ADAPTIVE_CONTROLLER_HPP

#include <cstddef>
#include "include/adaptive/ring_buffer.h"
#include "include/core/FIFO.h"
#include "include/core/LRU.h"

struct AdaptiveParams {
    std::size_t window = 100; //Default  
    std::size_t interval = 25; //Default
};

class AdaptiveController {
    private:
        RingBuffer window;          // last W GET keys (oldest -> newest)
        FIFO shadowFifo;
        LRU shadowLru;
        AdaptiveParams params;
        std::size_t getsSeen = 0; 
 
    public:
        
}; 

#endif // ADAPTIVE_CONTROLLER_HPP