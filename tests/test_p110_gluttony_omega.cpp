#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>
#include "hardware/tr_b158_engine.hpp"
int main(int argc, char** argv) {
 const char* path = (argc > 1) ? argv[1] : "vault/weights/math.trw158";
 std::vector<tr::b158::TensorIsotope> iso;
 assert(tr::b158::load_trw158(path, iso));
 assert(!iso.empty() && iso[0].n_weights >= 64);
 std::vector<float> x(64, 1.0f), y(64, 0.0f);
 tr::b158::bitlinear_matvec(iso[0], x.data(), y.data(), 64, 64);
 float energy = 0.0f; for (float v : y) energy += std::fabs(v);
 assert(energy > 0.0f);
 std::printf("P110 OMEGA C++17 BITLINEAR EXEC PASS! tensors=%zu first=%s gamma=%.4f cos=%.4f y_L1=%.2f\n",
             iso.size(), iso[0].name, iso[0].gamma, iso[0].cosine_sim, energy);
 return 0;
}
