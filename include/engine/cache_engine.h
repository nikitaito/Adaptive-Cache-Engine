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
        Mode GetMode() const;
        Policy GetPolicy() const;

        GetResult Get(std::string&);
        PutResult Put(std::string&);
        bool Remove(std::string&);
        void Clear();

 
       
};




#endif // CACHE_ENGINE
