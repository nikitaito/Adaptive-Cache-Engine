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

struct GetResult {                        
    Get get_status; 
    std::optional<std::string> value;   
};


class ICache {
    public:
        virtual ~ICache() = default;
        virtual GetResult get(const std::string& key) = 0;  
        virtual PutResult put(const std::string& key, const std::string& value) = 0;
        virtual bool remove(const std::string& key) = 0;  
        virtual void clear() = 0;

        virtual std::size_t size() const = 0;
        virtual std::size_t capacity() const = 0;
        virtual Policy policy() const = 0;

        
        virtual std::vector<std::pair<std::string, std::string>> snapshot() const = 0; //take information from table
};



#endif // Icache