#include <ExampleApp.hxx>

#include <spdlog/spdlog.h>

#include <SDL3/SDL_main.h>

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

	spdlog::info("Hello, World!\n");
	auto app = std::make_unique<sui::ExampleApp>();
	app->run();
	spdlog::info("Goodbye!\n");
	return 0;
}