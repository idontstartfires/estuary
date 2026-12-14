#pragma once

#include <enum/enum.hpp>
#include <string>
#include <fmt/format.h>

struct NameComponent
{
    std::string first;
    std::string last;

    NameComponent()
    {}

    NameComponent(int gender)
    {
        first = Enum::random(fmt::format("name/first-{}", gender));
        last = Enum::random("name/last");
    }

    NameComponent(int gender, std::string surname)
    {
        first = Enum::random(fmt::format("name/first-{}", gender));
        last = surname;
    }
};
