#include "application.h"
#include "model.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <file>.obj" << std::endl;
    }

    Application app("Final Project");
    app.model(argv[1]);

    if (argc < 4 && argc > 2) {
        app.set_min_render_side(std::atoi(argv[2]));
    }

    app.run();

    return 0;
}
