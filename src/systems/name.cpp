#include "name.hpp"

void NameSystem::update(World& world, float dt)
{}

void NameSystem::randomize(World& world)
{
    for (EntityId entity : entities) {
        NameComponent& name = world.getComponent<NameComponent>(entity);
        name = NameComponent(0);
    }
}
