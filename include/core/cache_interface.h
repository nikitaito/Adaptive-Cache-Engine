#ifndef Icache
#define Icache
#include <optional>
#include <string>
#include <vector>

enum class Policy { FIFO, LRU, LFU };
enum class Get {HIT, Miss};

struct PutResult {
    bool inserted;                         
    std::optional<std::string> evictedKey;  
};

class ICache {
    public:
        virtual ~ICache() = default;
};



#endif // Icache