#include <iostream>
#include <random>
#include <vector>

class PlanarSurfaceCode {
   private:
    int dist;
    std::vector<bool> bits;
    std::vector<bool> syndromes;

   public:
    PlanarSurfaceCode(int n) : dist(n) {
        bits.resize(dist * dist + (dist - 1) * (dist - 1), false);
        syndromes.resize(2 * dist * dist - 2 * dist, false);
    }

    void calc_syndromes() {
        for (int idx = 0; idx < syndromes.size(); ++idx) {
            int q = idx / (2 * dist - 1);
            int r = idx % (2 * dist - 1);
            if (r >= dist - 1) continue;  // 面シンドロームのみ計算
            bool parity = false;

            if (q > 0 || r >= dist) {
                parity ^= bits[idx - (dist - 1)];
            }
            if (q < dist - 1) {
                parity ^= bits[idx + dist];
            }
            if (r != dist - 1) {
                parity ^= bits[idx];
            }
            if (r != 2 * dist - 2) {
                parity ^= bits[idx + 1];
            }
            syndromes[idx] = parity;
        }
    }

    void apply_errors(double ERR_PROB) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<> dis(0.0, 1.0);

        for (size_t i = 0; i < bits.size(); ++i) {
            if (dis(gen) < ERR_PROB) {
                bits[i] = !bits[i];
            }
        }
        calc_syndromes();
    }

    std::vector<bool> get_bits() const { return bits; }

    std::vector<bool> get_syndromes() { return syndromes; }

    int get_bit_index(int row, int col) const {
        if ((row + col) % 2 != 0) {
            throw std::invalid_argument(
                "Invalid bit position: must be on even coordinates.");
        }
        int idx = row / 2 * (2 * dist - 1);
        if (col % 2 == 0) {
            idx += col / 2;
        } else {
            idx += dist;
            idx += (col - 1) / 2;
        }

        return idx;
    }

    int get_syndrome_index(int row, int col) const {
        if ((row + col) % 2 != 1) {
            throw std::invalid_argument(
                "Invalid syndrome position: must be on odd coordinates.");
        }
        int idx = row / 2 * (2 * dist - 1);
        if (col % 2 == 1) {
            idx += col / 2;
        } else {
            idx += dist - 1;
            idx += col / 2;
        }

        return idx;
    }

    std::pair<int, int> get_bit_position(int idx) const {
        int q = idx / (2 * dist - 1);
        int r = idx % (2 * dist - 1);
        int row, col;
        if (r < dist) {
            row = 2 * q;
            col = 2 * r;
        } else {
            row = 2 * q + 1;
            col = 2 * r - 2 * dist + 1;
        }
        return {row, col};
    }

    std::pair<int, int> get_syndrome_position(int idx) const {
        int q = idx / (2 * dist - 1);
        int r = idx % (2 * dist - 1);
        int row, col;
        if (r < dist - 1) {
            row = 2 * q;
            col = 2 * r + 1;
        } else {
            row = 2 * q + 1;
            col = 2 * r - 2 * dist + 2;
        }
        return {row, col};
    }

    // ビジュアライザ
    void visualize() {
        calc_syndromes();
        int size = 2 * dist - 1;

        std::cout << "\n[ Lattice Visualizer (d=" << dist << ") ]\n";
        std::cout << "  (Bit: 0/1, Syndrome: +/X)\n\n";

        int bit_count = 0;
        int syn_count = 0;
        for (int i = 0; i < size; ++i) {
            for (int j = 0; j < size; ++j) {
                if ((i + j) % 2 == 0) {
                    // Bit
                    if (bits[bit_count]) {
                        std::cout << "\033[1;31m1\033[0m";  // エラーBit: 赤
                    } else {
                        std::cout << "0";
                    }
                    bit_count++;
                } else {
                    // Syndrome
                    if (syndromes[syn_count]) {
                        std::cout
                            << "\033[1;33mX\033[0m";  // 発火Syndrome: 黄
                    } else {
                        std::cout << "+";
                    }
                    syn_count++;
                }
                if (j < size - 1) {
                    bool red_edge = false;
                    if (i % 2 == 0) {
                        if (j % 2 == 0) {
                            if (bits[get_bit_index(i, j)]) red_edge = true;
                        } else {
                            if (bits[get_bit_index(i, j + 1)]) red_edge = true;
                        }
                    }
                    if (red_edge) {
                        std::cout << " \033[1;31m-\033[0m ";
                    } else {
                        std::cout << " - ";
                    }
                }
            }
            std::cout << "\n";

            if (i < size - 1) {
                for (int j = 0; j < size; ++j) {
                    bool red_edge = false;
                    if (j % 2 != 0) {
                        if (i % 2 != 0) {
                            if (bits[get_bit_index(i, j)]) red_edge = true;
                        } else {
                            if (bits[get_bit_index(i + 1, j)]) red_edge = true;
                        }
                    }
                    if (red_edge) {
                        std::cout << "\033[1;31m|\033[0m   ";
                    } else {
                        std::cout << "|   ";
                    }
                }
                std::cout << "\n";
            }
        }
        std::cout << "\n";
    }

    void flip_between_syndromes(const std::pair<int, int>& syn1,
                                const std::pair<int, int>& syn2) {
        int row1 = syn1.first;
        int row2 = syn2.first;
        int col1 = syn1.second;
        int col2 = syn2.second;
        if (row1 < row2) {
            for (int r = row1 + 1; r <= row2; r += 2) {
                int idx = get_bit_index(r, col1);
                bits[idx] = !bits[idx];
            }
        } else if (row1 > row2) {
            for (int r = row1 - 1; r >= row2; r -= 2) {
                int idx = get_bit_index(r, col1);
                bits[idx] = !bits[idx];
            }
        }
        if (col1 < col2) {
            for (int c = col1 + 1; c <= col2; c += 2) {
                int idx = get_bit_index(row2, c);
                bits[idx] = !bits[idx];
            }
        } else if (col1 > col2) {
            for (int c = col1 - 1; c >= col2; c -= 2) {
                int idx = get_bit_index(row2, c);
                bits[idx] = !bits[idx];
            }
        }
    }

    void flip_to_boundary(const std::pair<int, int>& syn) {
        int row = syn.first;
        int col = syn.second;
        int d = std::min(
            {col + 1, -col + 2 * dist - 2});
        if (d == col + 1) {
            for (int c = col - 1; c >= 0; c -= 2) {
                int idx = get_bit_index(row, c);
                bits[idx] = !bits[idx];
            }
        } else if (d == -col + 2 * dist - 2) {
            for (int c = col + 1; c < 2 * dist - 1; c += 2) {
                int idx = get_bit_index(row, c);
                bits[idx] = !bits[idx];
            }
        }
    }
};
