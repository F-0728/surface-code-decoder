#include <vector>

#include "../library/blossom5-v2.05.src/PerfectMatching.h"

class WeightedGraph {
   private:
    int V;
    std::vector<std::vector<std::pair<std::pair<int, int>, int>>> G;

   public:
    WeightedGraph(int n) : V(n) { G.resize(V); }

    void add_edge(int u, int v, int weight) {
        G[u].push_back({{v, u}, weight});
        G[v].push_back({{u, v}, weight});
    }

    std::vector<std::pair<int, int>> MWPM() {
        int edgeNumMax = 0;
        for (int i = 0; i < V; ++i) {
            edgeNumMax += G[i].size();
        }
        edgeNumMax /= 2;

        PerfectMatching* pm = new PerfectMatching(V, edgeNumMax);
        pm->options.verbose = false;

        for (int u = 0; u < V; ++u) {
            for (const auto& edge : G[u]) {
                int v = edge.first.first;
                int weight = edge.second;
                if (u < v) {
                    pm->AddEdge(u, v, weight);
                }
            }
        }

        pm->Solve();

        std::vector<std::pair<int, int>> matching;
        for (int u = 0; u < V; ++u) {
            int v = pm->GetMatch(u);
            if (u < v) {
                matching.push_back({u, v});
            }
        }

        delete pm;
        return matching;
    }
};
