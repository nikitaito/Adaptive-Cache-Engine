#include "adaptive/adaptive_controller.h"
#include <stdexcept>

using namespace std;

AdaptiveController::AdaptiveController(size_t capacity, AdaptiveParams p, Policy start): window(p.window),      
      Fifo(capacity),
      Lru(capacity),
      params(p),
      initial(start),
      current(start) {
    if (p.interval == 0) {
        throw invalid_argument("AdaptiveController interval must be > 0");
    }
}

void AdaptiveController::ReceiveGet(const string value){
    window.push(value);
    ++getsSeen;
}

size_t AdaptiveController::GetReceived() const{
    return getsSeen;
}

size_t AdaptiveController::WindowSize() const {
    return window.size(); 
}

AdaptiveParams AdaptiveController::GetParams() const { 
    return params; 
}

bool AdaptiveController::Is_EvaluationTime() const {
    return getsSeen >= params.window &&(getsSeen - params.window) % params.interval == 0;
}

Policy AdaptiveController::Evaluate() {
    Fifo.clear();
    Lru.clear();
 
    size_t hitsFifo = 0;
    size_t hitsLru = 0;

    for (size_t i = 0; i < window.size(); ++i) {
        const string& key = window.at(i);
 
        if (Fifo.get(key).get_status == Get::HIT) 
            ++hitsFifo;
        else 
            Fifo.put(key, "");
 
        if (Lru.get(key).get_status == Get::HIT) 
            ++hitsLru;
        else 
            Lru.put(key, "");
    }
 
    if (hitsLru > hitsFifo) current = Policy::LRU;
    else if (hitsFifo > hitsLru) current = Policy::FIFO;
 
    return current;
}

void AdaptiveController::reset(){
    window.clear();
    Fifo.clear();
    Lru.clear();
    getsSeen = 0;
    current = initial;
}
