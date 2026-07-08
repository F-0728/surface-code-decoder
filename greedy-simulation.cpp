#include <chrono>
#include <iostream>
#include <set>
#include <vector>

#include "matching/greedy-matching.hpp"
#include "planar-surface-code.hpp"

int main() {
    int DIST = 20;
    PlanarSurfaceCode code(DIST);

    double ERR_PROB = 0.1;
    code.apply_errors(ERR_PROB);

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

    std::chrono::steady_clock::time_point start =
        std::chrono::steady_clock::now();
    std::vector<std::pair<int, int>> matching =
        run_greedy_matching(syndrome_positions, DIST);
    std::chrono::steady_clock::time_point end =
        std::chrono::steady_clock::now();

    auto duration =
        std::chrono::duration_cast<std::chrono::microseconds>(end - start);

    std::cout << "\n[ Greedy Matching ]\n";
    for (const auto& [u, v] : matching) {
        if (v != -1) {
            std::cout << "Match syndrome " << error_positions[u]
                      << " with syndrome " << error_positions[v] << "\n";
            code.flip_between_syndromes(
                code.get_syndrome_position(error_positions[u]),
                code.get_syndrome_position(error_positions[v]));
        } else {
            std::cout << "Match syndrome " << error_positions[u]
                      << " with boundary\n";
            code.flip_to_boundary(
                code.get_syndrome_position(error_positions[u]));
        }
    }

    std::cout << "\n[ After Correction ]\n";
    code.visualize();

    std::vector<bool> bits = code.get_bits();
    syndromes = code.get_syndromes();
    std::set<std::pair<int, int>> matched_with_boundary;
    for (auto& [u, v] : matching) {
        if (u > v) std::swap(u, v);
        if (u < K && v >= K) {
            matched_with_boundary.insert(
                {code.get_syndrome_position(error_positions[u])});
        }
    }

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
