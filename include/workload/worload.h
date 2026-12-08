#ifndef WORKLOAD_H
#define WORKLOAD_H

#include <vector>
#include <string>

enum class OpType {GET , PUT , REMOVE};
struct Op{
    OpType type;
    std :: string key;
    std :: string value;
};

using Workload = std::vector<Op>;

#endif 
