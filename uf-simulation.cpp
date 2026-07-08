#include <chrono>
#include <iostream>
#include <vector>

#include "matching/union-find-matching.hpp"
#include "planar-surface-code.hpp"

int main() {
    int DIST = 7;
    PlanarSurfaceCode code(DIST);

    double ERR_PROB = 0.1;
    code.apply_errors(ERR_PROB);

    int STEPS = 2;

    code.visualize();

    std::vector<bool> syndromes = code.get_syndromes();

    std::vector<int> error_positions;
    for (int i = 0; i < syndromes.size(); ++i) {
        if (syndromes[i]) {
            error_positions.push_back(i);
        }
    }
    int K = error_positions.size();
    std::vector<std::pair<int, int>> syndrome_positions(K);
    for (int i = 0; i < K; ++i) {
        syndrome_positions[i] = code.get_syndrome_position(error_positions[i]);
    }

    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    auto result = run_union_find_matching(syndrome_positions, DIST, STEPS);
    std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
    auto matching = result.first;

    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

    std::cout << "\n[ Union-Find Matching ]\n";
    for (const auto& [pos1, pos2] : matching) {
        if (pos2.first != -1) {
            code.flip_between_syndromes(pos1, pos2);
        } else {
            code.flip_to_boundary(pos1);
        }
    }

    std::cout << "\n[ After Correction ]\n";
    code.visualize();

    std::vector<bool> bits = code.get_bits();
    bool correction_failed = false;
    for (int i = 0; i < 2 * DIST - 1; i += 2) {
        std::pair<int, int> idx = {i, 2};
        if (bits[code.get_bit_index(idx.first, idx.second)]) {
            correction_failed = !correction_failed;
        }
    }

    std::cout << "\n[ Logical Error Detection ]\n";
    if (correction_failed) {
        std::cout << "Error Correction Failed!!!!!\n";
    } else {
        std::cout << "Error Successfully Corrected.\n";
    }

    return 0;
}
