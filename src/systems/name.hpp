#pragma once

#include <world/world.hpp>
#include <components/name.hpp>


class NameSystem : public System
{
  public:
    void update(World&, float);
    void randomize(World&);
};

