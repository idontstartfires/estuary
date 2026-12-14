#pragma once

#include <vector>
#include <string>

#include "entity.hpp"
#include "component.hpp"
#include "system.hpp"

class World {
    EntityMan entityMan;
    ComponentMan componentMan;
    SystemMan systemMan;

  public:

    void init() {
    }

    /* Entity */
    EntityId createEntity() {
        return entityMan.createEntity();
    }

    void destroyEntity(EntityId entity) {
        entityMan.destroyEntity(entity);
        componentMan.entityDestroyed(entity);
        systemMan.entityDestroyed(entity);
    }

    /* Component */
    template<typename T>
    void registerComponent() {
        componentMan.registerComponent<T>();
    }

    template<typename T>
    void addComponent(EntityId entity, T component) {
        componentMan.addComponent<T>(entity, component);

        auto signature = entityMan.getSignature(entity);
        signature.set(componentMan.getComponentType<T>(), true);
        entityMan.setSignature(entity, signature);

        systemMan.entitySignatureChanged(entity, signature);
    }

    template<typename T>
    void removeComponent(EntityId entity) {
        componentMan.removeComponent<T>(entity);

        auto signature = entityMan.getSignature(entity);
        signature.set(componentMan.getComponentType<T>(), false);
        entityMan.setSignature(entity, signature);

        systemMan.entitySignatureChanged(entity, signature);
    }

    template<typename T>
    T& getComponent(EntityId entity) {
        return componentMan.getComponent<T>(entity);
    }

    template<typename T>
    ComponentType getComponentType() {
        return componentMan.getComponentType<T>();
    }

    /* System */
    template<typename T>
    std::shared_ptr<T> registerSystem() {
        return systemMan.registerSystem<T>();
    }

    template<typename T>
    void setSystemSignature(Signature signature) {
        systemMan.setSignature<T>(signature);
    }

    uint32_t entityCount()
    {
        return entityMan.livingEntityCount();
    }

};
