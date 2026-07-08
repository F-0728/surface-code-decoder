#ifndef GREEDY_MATCHING_HPP
#define GREEDY_MATCHING_HPP

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

std::vector<std::pair<int, int>> run_greedy_matching(
    const std::vector<std::pair<int, int>>& syndrome_positions, int DIST) {
    int K = syndrome_positions.size();
    std::vector<std::pair<int, int>> matching;
    if (K == 0) return matching;

    struct Edge {
        int u;
        int v;
        int weight;
        bool operator<(const Edge& other) const { return weight < other.weight; }
    };

    std::vector<Edge> edges;

    for (int i = 0; i < K; ++i) {
        for (int j = i + 1; j < K; ++j) {
            int weight =
                std::abs(syndrome_positions[i].first -
                         syndrome_positions[j].first) +
                std::abs(syndrome_positions[i].second -
                         syndrome_positions[j].second);
            edges.push_back({i, j, weight});
        }
    }

    for (int i = 0; i < K; ++i) {
        int dist_to_boundary =
            std::min({syndrome_positions[i].second + 1,
                      -syndrome_positions[i].second + 2 * DIST - 1});
        edges.push_back({i, -1, dist_to_boundary});
    }

    std::sort(edges.begin(), edges.end());

    std::vector<bool> matched(K, false);
    int matched_count = 0;

    for (const auto& edge : edges) {
        if (matched_count == K) break;

        if (edge.v == -1) {
            if (!matched[edge.u]) {
                matched[edge.u] = true;
                matched_count++;
                matching.push_back({edge.u, -1});
            }
        } else {
            if (!matched[edge.u] && !matched[edge.v]) {
                matched[edge.u] = true;
                matched[edge.v] = true;
                matched_count += 2;
                matching.push_back({edge.u, edge.v});
            }
        }
    }

    return matching;
}

#endif  // GREEDY_MATCHING_HPP
