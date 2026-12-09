#ifndef CACHE_ENGINE
#define CACHE_ENGINE

#include "adaptive/adaptive_controller.h"
#include "core/cache_interface.h"
#include "core/state.h"

#include <optional>

enum class Mode {FIFO , LRU , ADAPTIVE};

class CacheEngine
{
    private:
        
    public:
        CacheEngine(std::size_t);
        void SetMode(Mode , std::optional<AdaptiveParams>);
 
       
};




#endif // CACHE_ENGINE
