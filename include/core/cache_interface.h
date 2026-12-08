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
        virtual Get get(const std::string& key) = 0;  
        virtual PutResult put(const std::string& key, const std::string& value) = 0;
        virtual bool remove(const std::string& key) = 0;  
        virtual void clear() = 0;

        
};



#endif // Icache