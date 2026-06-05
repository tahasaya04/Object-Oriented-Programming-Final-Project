#include <ctime>
#include <cstdlib>
#include "Frontend.h"


int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    Frontend app;
    app.run();
    return 0;
}
