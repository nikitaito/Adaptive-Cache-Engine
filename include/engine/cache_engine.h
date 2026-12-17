#ifndef CACHE_ENGINE
#define CACHE_ENGINE

#include "adaptive/adaptive_controller.h"
#include "core/cache_interface.h"
#include "core/state.h"
#include "core/FIFO.h"
#include "core/LRU.h"
#include <memory>
#include <optional>

enum class Mode {FIFO , LRU , ADAPTIVE};

class CacheEngine
{
    private:
        std::size_t cap;
        Mode mode = Mode::FIFO;
        std::unique_ptr<ICache> active_cache;
        std::unique_ptr<AdaptiveController> controller;
        Stats stats;
        AdaptiveParams ADP_params;
        void SwitchPolicy(Policy);
    public:
        CacheEngine(std::size_t);
        void SetMode(Mode, std::optional<AdaptiveParams> = std::nullopt);
        Mode GetMode() const;
        Policy GetPolicy() const; 

        GetResult Get(const std::string&);
        PutResult Put(const std::string&, const std::string&);
        bool Remove(const std::string&);
        void Clear(); 

        Stats GetState() const;
        std::size_t Capacity() const;
        std::size_t Size() const;
        AdaptiveParams adaptive_params() const;
        std::vector<std::pair<std::string, std::string>> GetCacheData() const;
        
};




#endif // CACHE_ENGINE
