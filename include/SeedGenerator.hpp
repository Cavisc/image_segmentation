#ifndef SEED_GENERATOR_HPP
#define SEED_GENERATOR_HPP

#include "IFT.hpp"

#include <vector>

// Gera sementes em grade, espalhadas por igual pela imagem.
// Cada semente recebe um rótulo diferente (0, 1, 2 ...), então cada uma vira uma região.
// O número de sementes gerado fica bem perto de numSeeds, mas pode não ser exato, porque a grade precisa ter um número inteiro de linhas e colunas.
std::vector<Seed> generateGridSeeds(
    int width,
    int height,
    int numSeeds
);

#endif