#pragma once

#include <set>
#include <unordered_map>
#include <memory>

#include "entity.hpp"

class System {
  public:
    std::set<EntityId> entities;
    void init() {}
};


class SystemMan {
    std::unordered_map<const char*, Signature> signatures;
    std::unordered_map<const char*, std::shared_ptr<System>> systems;

  public:
    template<typename T>
    std::shared_ptr<T> registerSystem() {
        const char* typeName = typeid(T).name();

        assert(systems.find(typeName) == systems.end() && "system doubled");

        auto system = std::make_shared<T>();

        systems.insert({typeName, system});
        return system;
    }

    template<typename T>
    void setSignature(Signature signature) {
        const char* typeName = typeid(T).name();
        assert(systems.find(typeName) != systems.end() && "system used before registered");
        signatures.insert({typeName, signature});
    }

    void entityDestroyed(EntityId entity) {
        for (auto const& pair : systems) {
            auto const& system = pair.second;
            system->entities.erase(entity);
        }
    }

    void entitySignatureChanged(EntityId entity, Signature entitySignature) {
        for (auto const& pair : systems) {
            auto const& type = pair.first;
            auto const& system = pair.second;
            auto const& systemsignature = signatures[type];

            if ((entitySignature & systemsignature) == systemsignature) {
                system->entities.insert(entity);
            }
            else {
                system->entities.erase(entity);
            }
        }
    }
};
