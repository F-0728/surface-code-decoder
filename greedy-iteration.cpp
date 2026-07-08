#include <chrono>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <vector>

#include "matching/greedy-matching.hpp"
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
        std::vector<std::pair<int, int>> syndrome_positions(K);
        for (int i = 0; i < K; ++i) {
            syndrome_positions[i] =
                code.get_syndrome_position(error_positions[i]);
        }

        std::chrono::steady_clock::time_point start =
            std::chrono::steady_clock::now();
        std::vector<std::pair<int, int>> matching =
            run_greedy_matching(syndrome_positions, DIST);
        std::chrono::steady_clock::time_point end =
            std::chrono::steady_clock::now();

        auto duration =
            std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        std::ofstream file("elapsed-time/greedy/" + std::to_string(DIST) + "_" +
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
    std::ofstream outfile("err-rate/greedy/" + std::to_string(DIST) + "_" +
                          prob_str + ".txt");
    outfile << "Total iterations: " << ITERATIONS << "\n";
    outfile << "Successful corrections: " << count << "\n";
    outfile << "Success rate: " << (double)count / ITERATIONS * 100 << "%\n";
    outfile.close();

    return 0;
}
