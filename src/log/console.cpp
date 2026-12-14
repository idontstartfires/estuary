#include "log.hpp"

namespace Log
{
    void Console::init()
    {
        spdlog::set_pattern("[%^%l%$] %v");
    }
};
