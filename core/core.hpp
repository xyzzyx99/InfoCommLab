#pragma once
#include "sim.hpp"
#include <string>
namespace info {
std::string request(const std::string& query,Runner mpi=nullptr,Runner gpu=nullptr);
}
