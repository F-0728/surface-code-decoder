#ifndef UNION_FIND_MATCHING_HPP
#define UNION_FIND_MATCHING_HPP

#include <atcoder/dsu>
#include <queue>
#include <unordered_map>
#include <utility>
#include <vector>

#include "greedy-matching.hpp"

std::pair<std::vector<std::pair<std::pair<int, int>, std::pair<int, int>>>, int>
run_union_find_matching(const std::vector<std::pair<int, int>>& syndrome_positions,
                        int DIST, int max_r) {
    std::vector<std::pair<std::pair<int, int>, std::pair<int, int>>> matching;
    int K = syndrome_positions.size();
    if (K == 0) return {matching, 0};

    atcoder::dsu dsu(K + 1);
    const int BOUNDARY_ID = K;

    std::vector<int> parity(K + 1, 1);
    parity[BOUNDARY_ID] = 0;
    std::vector<bool> has_boundary(K + 1, false);
    has_boundary[BOUNDARY_ID] = true;

    const int GRID_SIZE = 2 * DIST - 1;
    auto get_node_id = [GRID_SIZE](int r, int c) { return r * GRID_SIZE + c; };

    std::vector<int> visited_root(GRID_SIZE * GRID_SIZE, -1);
    std::queue<int> current_queue;

    for (int i = 0; i < K; ++i) {
        int node_id = get_node_id(syndrome_positions[i].first, syndrome_positions[i].second);
        visited_root[node_id] = i;
        current_queue.push(node_id);
    }

    int steps = 0;
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    int active_odd_clusters = K;

    while (!current_queue.empty()) {
        if (steps >= max_r) break;
        if (active_odd_clusters == 0) break;

        steps++;
        std::queue<int> next_queue;
        int q_size = current_queue.size();

        for (int i = 0; i < q_size; ++i) {
            int u = current_queue.front();
            current_queue.pop();

            int r_u = visited_root[u];
            int leader_u = dsu.leader(r_u);

            if (parity[leader_u] % 2 == 0 || has_boundary[leader_u]) continue;

            int curr_r = u / GRID_SIZE;
            int curr_c = u % GRID_SIZE;

            for (int d = 0; d < 4; ++d) {
                int next_r = curr_r + dr[d];
                int next_c = curr_c + dc[d];

                if (next_c < 0 || next_c >= GRID_SIZE) {
                    leader_u = dsu.leader(r_u);
                    if (!has_boundary[leader_u]) {
                        if (parity[leader_u] % 2 != 0) {
                            active_odd_clusters--;
                        }
                        dsu.merge(r_u, BOUNDARY_ID);
                        int new_leader = dsu.leader(BOUNDARY_ID);
                        parity[new_leader] = 0;
                        has_boundary[new_leader] = true;
                    }
                    continue;
                }
                if (next_r < 0 || next_r >= GRID_SIZE) continue;

                int v = get_node_id(next_r, next_c);

                if (visited_root[v] != -1) {
                    int r_v = visited_root[v];
                    leader_u = dsu.leader(r_u);
                    int leader_v = dsu.leader(r_v);

                    if (leader_u != leader_v) {
                        bool u_active = (parity[leader_u] % 2 != 0 && !has_boundary[leader_u]);
                        bool v_active = (parity[leader_v] % 2 != 0 && !has_boundary[leader_v]);

                        int new_parity = (parity[leader_u] + parity[leader_v]) % 2;
                        bool new_boundary = has_boundary[leader_u] || has_boundary[leader_v];
                        if (new_boundary) new_parity = 0;

                        dsu.merge(r_u, r_v);
                        int new_leader = dsu.leader(r_u);
                        parity[new_leader] = new_parity;
                        has_boundary[new_leader] = new_boundary;

                        if (u_active) active_odd_clusters--;
                        if (v_active) active_odd_clusters--;
                        if (new_parity % 2 != 0 && !new_boundary) {
                            active_odd_clusters++;
                        }
                    }
                } else {
                    visited_root[v] = r_u;
                    next_queue.push(v);
                }
            }
        }
        current_queue = std::move(next_queue);
    }

    std::unordered_map<int, std::vector<std::pair<int, int>>> clusters;
    for (int i = 0; i < K; ++i) {
        clusters[dsu.leader(i)].push_back(syndrome_positions[i]);
    }

    for (const auto& [leader, positions] : clusters) {
        (void)leader;
        auto index_matching = run_greedy_matching(positions, DIST);
        for (const auto& [u, v] : index_matching) {
            if (v == -1) {
                matching.push_back({positions[u], {-1, -1}});
            } else {
                matching.push_back({positions[u], positions[v]});
            }
        }
    }

    return {matching, steps};
}

#endif  // UNION_FIND_MATCHING_HPP
