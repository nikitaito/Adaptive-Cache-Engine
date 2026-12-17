#include "engine/cache_engine.h"
#include <stdexcept>

using namespace std;

static unique_ptr<ICache> makeCache(Policy policy, size_t capacity) {
    switch (policy) {
        case Policy::FIFO: 
            return make_unique<FIFO>(capacity);
        case Policy::LRU:  
            return make_unique<LRU>(capacity);
        default:           
            throw invalid_argument("CacheEngine: unsupported policy");
    }
}


