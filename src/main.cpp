#include "App.hpp"

int main() {
    try {
        App app;
        app.run();
    } catch (const std::exception& e) {
        // If we get here, something went very wrong at startup
        return 1;
    }
    return 0;
}
