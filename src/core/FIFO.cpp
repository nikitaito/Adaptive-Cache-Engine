#include "core/FIFO.h"

using namespace std;

FIFO :: FIFO(size_t c){
    cap = c;
}

GetResult FIFO :: get(const std::string& key) {
    if (index.find(key) == index.end())
        return GetResult{Get::Miss , nullopt};

    return GetResult{Get :: HIT , index[key]->value};
};

PutResult FIFO::put(const std::string& key, const std::string& value) {
    // case 1: 
    auto it = index.find(key);
    if (it != index.end()) {
        it->second->value = value;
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

bool FIFO::remove(const std::string& key) {
    if(index.find(key) == index.end())
        return false;

    Node * n = index[key];
    list.Delete(n);
    index.erase(key);
    return true;
}


void FIFO::clear() {
    list.clear();
    index.clear();
};

size_t FIFO::size() const{
    return list.size();
};

size_t FIFO::capacity() const{
    return cap;
};

Policy FIFO::policy() const {
    return Policy::FIFO;
};

vector<pair<string , string>> FIFO::snapshot() const{
    vector<pair<string, string>> result;
    result.reserve(list.size());

    Node* n = list.Back();
    for (size_t i = 0; i < list.size(); ++i) {
        result.emplace_back(n->key, n->value);
        n = n->before;
    }
    return result;
}