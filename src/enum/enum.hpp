#pragma once

#include <cstdlib>
#include <fstream>
#include <vector>
#include <string>

namespace Enum
{
    const std::string ROOT = "data/enum/";

    static std::string random(std::string type)
    {
        std::ifstream file(ROOT + type);

        std::string line;
        // I would love to get away from using this vector
        // but I also want to allow users to add names to the
        // enum list, so the list length is dynamic at runtime
        std::vector<std::string> lines;
        int i;
        for (i=0; getline(file, line); i++) {
            lines.push_back(line);
        }
        if (i == 0) {
            return "";
        }
        else {
            int index = std::rand() % i;
            return lines[index];
        }
    }
};
