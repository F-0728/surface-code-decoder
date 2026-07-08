#include "planar-surface-code.hpp"

int main() {
    std::cout << "=== Planar Surface Code Simulation ===\n";
    int DIST = 7;
    PlanarSurfaceCode code(DIST);

    std::cout << "[Initial State]\n";
    code.visualize();

    double ERR_PROB = 0.1;
    code.apply_errors(ERR_PROB);

    std::cout << "\n[After Random Errors (p=" << ERR_PROB << ")]\n";
    code.visualize();

    return 0;
}
