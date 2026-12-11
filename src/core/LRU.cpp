#include "core/LRU.h"
using namespace std;

LRU :: LRU(size_t s) {
    cap = s;
};


GetResult LRU :: get(const std::string& key) {
    if (index.find(key) == index.end())
        return GetResult{Get::Miss , nullopt};

    list.moveToFront(index[key]);
    return GetResult{Get :: HIT , index[key]->value};
};



