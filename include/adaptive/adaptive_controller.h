#ifndef ADAPTIVE_CONTROLLER_HPP
#define ADAPTIVE_CONTROLLER_HPP

#include <cstddef>

struct AdaptiveParams {
    std::size_t window = 100;   
    std::size_t interval = 25; 
};

class AdaptiveController {};   

#endif // ADAPTIVE_CONTROLLER_HPP