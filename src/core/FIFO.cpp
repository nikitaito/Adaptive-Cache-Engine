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


