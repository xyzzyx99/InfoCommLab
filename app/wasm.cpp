#include "core.hpp"
#include <emscripten/emscripten.h>
extern "C" EMSCRIPTEN_KEEPALIVE const char* infocomm_request(const char* query){static std::string result;result=info::request(query?query:"");return result.c_str();}
