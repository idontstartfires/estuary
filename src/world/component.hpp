#pragma once

#include <unordered_map>
#include <assert.h>
#include <memory>
#include "entity.hpp"

class IComponentArray {
  public:
    virtual ~IComponentArray() = default;
    virtual void entityDestroyed(EntityId entity) = 0;
};

template<typename T>
class ComponentArray : public IComponentArray {
  public:
    void insertData(EntityId entity, T component) {
        assert(indexMap.find(entity) == indexMap.end()
            && "component doubled");

        // Put new entry at end and update the maps
        size_t index = size;
        indexMap[entity] = index;
        entityMap[index] = entity;
        componentArray[index] = component;
        ++size;
    }

    void removeData(EntityId entity) {
        assert(indexMap.find(entity) != indexMap.end()
            && "tried to remove non-existent component");

        // Copy element at end into deleted element's place to maintain density
        size_t removedEntityIndex = indexMap[entity];
        size_t lastElementIndex = size - 1;
        componentArray[removedEntityIndex] = componentArray[lastElementIndex];

        // Update map to point to moved spot
        EntityId entityOfLastElement = entityMap[lastElementIndex];
        indexMap[entityOfLastElement] = removedEntityIndex;
        entityMap[removedEntityIndex] = entityOfLastElement;

        indexMap.erase(entity);
        entityMap.erase(lastElementIndex);

        --size;
    }

    T& getData(EntityId entity) {
        assert(indexMap.find(entity) != indexMap.end()
            && "Retrieving non-existent component.");

        // Return a reference to the entity's component
        return componentArray[indexMap[entity]];
    }

    void entityDestroyed(EntityId entity) override {
        if (indexMap.find(entity) != indexMap.end()){
            removeData(entity);
        }
    }

  private:
    std::array<T, MAX_ENTITIES> componentArray;
    std::unordered_map<EntityId, size_t> indexMap;
    std::unordered_map<size_t, EntityId> entityMap;
    size_t size;

};

class ComponentMan {
    std::unordered_map<const char*, ComponentType> componentTypes{};
    std::unordered_map<const char*, std::shared_ptr<IComponentArray>> componentArrays{};
    ComponentType nextComponentType{};

  public:
    template<typename T>
    void registerComponent() {
        const char* typeName = typeid(T).name();

        assert(componentTypes.find(typeName) == componentTypes.end()
            && "Registering component type more than once.");

        componentTypes.insert({typeName, nextComponentType});
        componentArrays.insert({typeName, std::make_shared<ComponentArray<T>>()});

        ++nextComponentType;
    }

    template<typename T>
    ComponentType getComponentType() {
        const char* typeName = typeid(T).name();

        assert(componentTypes.find(typeName) != componentTypes.end()
        	&& "Component not registered before use.");

        return componentTypes[typeName];
    }

    template<typename T>
    void addComponent(EntityId entity, T component) {
        getComponentArray<T>()->insertData(entity, component);
    }

    template<typename T>
    void removeComponent(EntityId entity) {
        getComponentArray<T>()->removeData(entity);
    }

    template<typename T>
    T& getComponent(EntityId entity) {
        return getComponentArray<T>()->getData(entity);
    }

    void entityDestroyed(EntityId entity) {
        for (auto const& pair : componentArrays)
        {
            auto const& component = pair.second;

            component->entityDestroyed(entity);
        }
    }

  private:
    template<typename T>
    std::shared_ptr<ComponentArray<T>> getComponentArray() {
        const char* typeName = typeid(T).name();

        assert(componentTypes.find(typeName) != componentTypes.end()
            && "Component not registered before use.");

        return std::static_pointer_cast<ComponentArray<T>>(componentArrays[typeName]);
    }
};
