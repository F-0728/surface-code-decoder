#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <queue>
#include <set>
#include <sstream>
#include <vector>

#include "matching/minimum-weight-perfect-matching.hpp"
#include "planar-surface-code.hpp"

int main(int argc, char* argv[]) {
    int count = 0;
    int DIST = std::stoi(argv[1]);
    double ERR_PROB = std::stod(argv[2]);

    int ITERATIONS = 10000;

    for (int iter = 0; iter < ITERATIONS; ++iter) {
        PlanarSurfaceCode code(DIST);
        code.apply_errors(ERR_PROB);

        std::vector<bool> syndromes = code.get_syndromes();

        std::vector<int> error_positions;
        for (int i = 0; i < syndromes.size(); ++i) {
            if (syndromes[i]) {
                error_positions.push_back(i);
            }
        }
        int K = error_positions.size();
        WeightedGraph graph(K);
        if (K % 2 == 1) {
            graph = WeightedGraph(K + 1);
        }

        std::set<std::pair<int, int>> syndrome_matched_through_boundary;

        for (int i = 0; i < K; ++i) {
            auto [row_i, col_i] =
                code.get_syndrome_position(error_positions[i]);
            int dist_to_boundary_i =
                std::min({col_i + 1, -col_i + 2 * DIST - 1});
            for (int j = i + 1; j < K; ++j) {
                auto [row_j, col_j] =
                    code.get_syndrome_position(error_positions[j]);
                int dist_to_boundary_j =
                    std::min({col_j + 1, -col_j + 2 * DIST - 1});
                int weight = std::abs(row_i - row_j) + std::abs(col_i - col_j);
                int boundary_weight = dist_to_boundary_i + dist_to_boundary_j;
                if (weight > boundary_weight) {
                    syndrome_matched_through_boundary.insert({i, j});
                }
                weight = std::min(weight, boundary_weight);
                graph.add_edge(i, j, weight);
            }
            if (K % 2 == 1) {
                graph.add_edge(i, K, dist_to_boundary_i);
            }
        }

        std::chrono::steady_clock::time_point start =
            std::chrono::steady_clock::now();
        std::vector<std::pair<int, int>> matching = graph.MWPM();
        std::chrono::steady_clock::time_point end =
            std::chrono::steady_clock::now();

        for (auto& [u, v] : matching) {
            if (u < K && v < K) {
                if (u > v) std::swap(u, v);
                int syn1 = error_positions[u];
                int syn2 = error_positions[v];
                if (syndrome_matched_through_boundary.count({u, v})) {
                    code.flip_to_boundary(code.get_syndrome_position(syn1));
                    code.flip_to_boundary(code.get_syndrome_position(syn2));
                } else {
                    code.flip_between_syndromes(
                        code.get_syndrome_position(syn1),
                        code.get_syndrome_position(syn2));
                }
            } else if (u < K) {
                int syn = error_positions[u];
                code.flip_to_boundary(code.get_syndrome_position(syn));
            }
        }

        auto duration =
            std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        std::ofstream file("elapsed-time/mwpm/" + std::to_string(DIST) + "_" +
                               std::to_string(ERR_PROB) + ".txt",
                           std::ios::app);
        if (file.is_open()) {
            file << duration.count() << " μs\n";
            file.close();
        } else {
            std::cout << "Could not open the file for writing elapsed time.\n";
        }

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

        if (!correction_failed) count++;
    }

    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2) << ERR_PROB;
    std::string prob_str = ss.str();
    std::ofstream outfile("err-rate/mwpm/" + std::to_string(DIST) + "_" +
                          prob_str + ".txt");
    outfile << "Total iterations: " << ITERATIONS << "\n";
    outfile << "Successful corrections: " << count << "\n";
    outfile << "Success rate: " << (double)count / ITERATIONS * 100 << "%\n";
    outfile.close();
    return 0;
}
