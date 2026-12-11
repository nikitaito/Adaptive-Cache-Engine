#ifndef LRU_H
#define LRU_H

#include "core/Doubly_Linked.h"
#include "core/cache_interface.h"
#include "core/state.h"
#include <unordered_map>


class LRU : public ICache
{
    private:
        std::unordered_map<std::string , Node*> index;
        DoublyLinkedList list;
        std::size_t cap;
        std::size_t size;
    public:
        LRU(std::size_t);

        virtual GetResult get(const std::string& key) override;  
        virtual PutResult put(const std::string& key, const std::string& value) override;
        virtual bool remove(const std::string& key) override;  
        virtual void clear() override;

        virtual std::size_t size() const override;
        virtual std::size_t capacity() const override;
        virtual Policy policy() const override;

        
        virtual std::vector<std::pair<std::string, std::string>> snapshot() const override;
};



#endif // LRU_H
