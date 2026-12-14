#pragma once

#include <stdint.h>
#include <assert.h>
#include <bitset>
#include <queue>
#include <array>

using EntityId = uint32_t;
const uint16_t MAX_ENTITIES = 1000;

using ComponentType = uint8_t;
const ComponentType MAX_COMPONENT_TYPES = 128;
const uint32_t MAX_COMPONENTS = 10000;

using Signature = std::bitset<MAX_COMPONENT_TYPES>;

class EntityMan
{

    std::queue<EntityId> availableEntities{};
    std::array<Signature, MAX_ENTITIES> signatures{};
    uint32_t m_livingEntityCount = 0;

  public:

    EntityMan()
    {
        for (EntityId entity=0; entity < MAX_ENTITIES; entity++) {
            availableEntities.push(entity);
        }
    }

    EntityId createEntity()
    {
        assert(m_livingEntityCount < MAX_ENTITIES && "entity limit reached");
        EntityId id = availableEntities.front();
        availableEntities.pop();
        ++m_livingEntityCount;

        return id;
    }

    void destroyEntity(EntityId entity) {
        assert(entity < MAX_ENTITIES && "entity out of range.");
        signatures[entity].reset();
        availableEntities.push(entity);
        --m_livingEntityCount;
    }

    void setSignature(EntityId entity, Signature signature) {
        assert(entity < MAX_ENTITIES && "EntityId out of range.");
        signatures[entity] = signature;
    }

    Signature getSignature(EntityId entity) {
        assert(entity < MAX_ENTITIES && "EntityId out of range.");
        return signatures[entity];
    }

    uint32_t livingEntityCount()
    {
        return m_livingEntityCount;
    }
};
