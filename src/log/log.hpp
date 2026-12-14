#pragma once

#define SPDLOG_FMT_EXTERNAL
#include <fmt/core.h>
#include <fmt/xchar.h>
#include <spdlog/spdlog.h>


namespace Log {

    class Console {
      public:
        static void init();
    };

    class File {
      public:
        static void init();
    };

};

#define LOG_info(...)      spdlog::info(__VA_ARGS__)
#define LOG_warn(...)      spdlog::warn(__VA_ARGS__)
#define LOG_critical(...)  spdlog::critical(__VA_ARGS__)
#define LOG_error(...)     spdlog::error(__VA_ARGS__)
