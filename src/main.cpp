#include <engine/app.hpp>
#include <systems/name.hpp>

#include <array>
#include <fstream>
#include <iostream>
#include <string_view>

namespace {

void showCharacters(World& world, const NameSystem& names,
                    const std::array<EntityId, 3>& characters)
{
    for (EntityId entity : characters) {
        std::cout << "  Entity " << entity;
        if (names.entities.contains(entity)) {
            const auto& name = world.getComponent<NameComponent>(entity);
            std::cout << " [matched]  " << name.first << ' ' << name.last << '\n';
        } else {
            std::cout << " [skipped]  No NameComponent\n";
        }
    }
    std::cout << std::flush;
}

int runEcsDemo()
{
    if (!std::ifstream(Enum::ROOT + "name/first-0") ||
        !std::ifstream(Enum::ROOT + "name/last")) {
        std::cerr << "Cannot open the name tables. Run Estuary from the project root.\n";
        return 1;
    }

    World world;
    world.registerComponent<NameComponent>();
    auto names = world.registerSystem<NameSystem>();
    Signature signature;
    signature.set(world.getComponentType<NameComponent>());
    world.setSystemSignature<NameSystem>(signature);

    const auto first = world.createEntity();
    const auto second = world.createEntity();
    const auto third = world.createEntity();
    const std::array characters{first, second, third};
    world.addComponent(first, NameComponent(0));
    world.addComponent(second, NameComponent(0));

    std::cout << "NameSystem matches entities with a NameComponent.\n"
                 "Created three characters and gave two of them names.\n";
    showCharacters(world, *names, characters);

    std::cout << "\nNameSystem randomizes the matched names.\n";
    names->randomize(world);
    showCharacters(world, *names, characters);

    std::cout << "\nMove NameComponent from entity " << first << " to entity "
              << third << ". All three entities still exist.\n";
    const auto transferredName = world.getComponent<NameComponent>(first);
    world.removeComponent<NameComponent>(first);
    world.addComponent(third, transferredName);
    showCharacters(world, *names, characters);

    std::cout << "\nNameSystem randomizes the new set of matched names.\n";
    names->randomize(world);
    showCharacters(world, *names, characters);
    return 0;
}

constexpr std::string_view usage =
    "Usage: estuary [--demo renderer|ecs]\n"
    "  renderer  Open the textured 3D scene (default).\n"
    "  ecs       Show how NameSystem matches entities in the console.\n";

}

int main(int argc, char *argv[])
{
    constexpr std::string_view demoPrefix = "--demo=";
    std::string_view demo = "renderer";
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        std::cout << usage;
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--demo") {
        demo = argv[2];
    } else if (argc == 2 && std::string_view(argv[1]).starts_with(demoPrefix)) {
        demo = std::string_view(argv[1]).substr(demoPrefix.size());
    } else if (argc != 1) {
        std::cerr << usage;
        return 2;
    }

    if (demo == "ecs") {
        return runEcsDemo();
    }
    if (demo != "renderer") {
        std::cerr << "Unknown demo '" << demo << "'.\n" << usage;
        return 2;
    }
    App app;
    return app.run(argc, argv);
}
