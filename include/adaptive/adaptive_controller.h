#ifndef ADAPTIVE_CONTROLLER_HPP
#define ADAPTIVE_CONTROLLER_HPP

#include <cstddef>
#include "include/adaptive/ring_buffer.h"
#include "include/core/FIFO.h"
#include "include/core/LRU.h"
#include <string>

struct AdaptiveParams {
    std::size_t window = 100; //Default  
    std::size_t interval = 25; //Default
};

class AdaptiveController {
    private:
        RingBuffer window;         
        FIFO Fifo;
        LRU Lru;
        AdaptiveParams params;
        std::size_t getsSeen = 0; 
        Policy initial;
        Policy current; 
 
    public:
        AdaptiveController(std::size_t capacity, AdaptiveParams p, Policy = Policy::FIFO);
        void ReceiveGet(const std::string );
        std::size_t GetReceived() const;
        std::size_t WindowSize() const; 
        AdaptiveParams GetParams() const;
        bool Is_EvaluationTime() const;
        Policy Evaluate(); 
        void reset();
}; 

#endif // ADAPTIVE_CONTROLLER_HPP