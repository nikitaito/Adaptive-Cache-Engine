#ifndef WORKLOAD_IO_H
#define WORKLOAD_IO_H

#include <iostream>
#include <string>

#include "workload/workload.h"

void WriteWorkload(std::ostream& out, const Workload& w, const std::string& header = "");
Workload ReadWorkload(std::istream& in);
void SaveWorkload(const std::string& path, const Workload& w, const std::string& header = "");
Workload LoadWorkload(const std::string& path);

#endif // WORKLOAD_IO_H
