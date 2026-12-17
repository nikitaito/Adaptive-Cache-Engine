#include "core/LRU.h"
using namespace std;

LRU :: LRU(size_t c) {
    cap = c;
};


GetResult LRU :: get(const std::string& key) {
    if (index.find(key) == index.end())
        return GetResult{Get::Miss , nullopt};

    list.moveToFront(index[key]);
    return GetResult{Get :: HIT , index[key]->value};
};

PutResult LRU::put(const std::string& key, const std::string& value) {
    // case 1: 
    auto it = index.find(key);
    if (it != index.end()) {
        it->second->value = value;
        list.moveToFront(it->second);
        return PutResult{false, std::nullopt};
    }

    // case 2: 
    std::optional<std::string> evicted;
    if (list.size() == cap) {
        Node* last = list.Back();
        evicted = last->key;
        index.erase(last->key);
        list.Delete(last);
    }

    // case 3: 
    Node* n = list.PushFront(key, value);   
    index[key] = n;
    return PutResult{true, evicted};
};

bool LRU::remove(const std::string& key) {
    if(index.find(key) == index.end())
        return false;

    Node * n = index[key];
    list.Delete(n);
    index.erase(key);
    return true;
}

void LRU::clear() {
    list.clear();
    index.clear();
};

size_t LRU::size() const{
    return list.size();
};

size_t LRU::capacity() const{
    return cap;
};

Policy LRU::policy() const {
    return Policy::LRU;
};

vector<pair<string , string>> LRU::snapshot() const{
    vector<pair<string, string>> result;
    result.reserve(list.size());

    Node* n = list.Back();
    for (size_t i = 0; i < list.size(); ++i) {
        result.emplace_back(n->key, n->value);
        n = n->before;
    }
    return result;
}


