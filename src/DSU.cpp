#include "DSU.hpp"

#include <cmath>
#include <numeric>
#include <stdexcept>
#include <utility>

DSU::DSU(int n, bool trackHistory) 
    : trackHistory(trackHistory) {

    if (n <= 0) {
        throw std::invalid_argument(
            "A quantidade de elementos deve ser positiva."
        );
    }

    parent.resize(n);
    rank.assign(n, 0);
    componentSize.assign(n, 1);

    // Cada elemento começa sendo seu proprio representante
    std::iota(parent.begin(), parent.end(), 0);

    if (trackHistory) {
        componentTreeNode.resize(n);
        std::iota(
            componentTreeNode.begin(),
            componentTreeNode.end(),
            0
        );
    }
}

int DSU::find(int vertex) {
    if (vertex < 0 ||
        vertex >= static_cast<int>(parent.size())) {
        throw std::out_of_range("Vertice invalido.");
    }

    // Compressao de caminho
    if (parent[vertex] != vertex) {
        parent[vertex] = find(parent[vertex]);
    }

    return parent[vertex];
}

bool DSU::unite(int a, int b) {
    if (trackHistory) {
        throw std::logic_error(
            "Use unite(a, b, weight) quando o historico estiver habilitado."
        );
    }

    return uniteInternal(a, b, false, 0.0);
}

bool DSU::unite(int a, int b, double weight) {
    if (!trackHistory) {
        throw std::logic_error(
            "O historico de unioes nao foi habilitado."
        );
    }

    if (!std::isfinite(weight) || weight < 0.0) {
        throw std::invalid_argument(
            "Peso de uniao invalido."
        );
    }

    return uniteInternal(a, b, true, weight);
}

bool DSU::uniteInternal(
    int a,
    int b,
    bool record,
    double weight
) {
    int rootA = find(a);
    int rootB = find(b);

    if (rootA == rootB) {
        return false;
    }

    int treeNodeA = -1;
    int treeNodeB = -1;

    if (record) {

        treeNodeA = componentTreeNode[rootA];
        treeNodeB = componentTreeNode[rootB];
    }

    // União por rank
    if (rank[rootA] < rank[rootB]) {
        std::swap(rootA, rootB);
    }

    parent[rootB] = rootA;

    componentSize[rootA] += componentSize[rootB];

    if (rank[rootA] == rank[rootB]) {
        rank[rootA]++;
    }

    // Registro opcional da hierarquia
    if (record) {
        int newNode = static_cast<int>(parent.size())
                    + static_cast<int>(mergeHistory.size());

        mergeHistory.emplace_back(
            treeNodeA,
            treeNodeB,
            weight
        );

        componentTreeNode[rootA] = newNode;
    }

    return true;
}

bool DSU::connected(int a, int b) {
    return find(a) == find(b);
}

int DSU::getComponentSize(int vertex) {
    return componentSize[find(vertex)];
}

int DSU::getComponentCount() const {
    int count = 0;

    for (int i = 0; i < static_cast<int>(parent.size()); i++) {
        if (parent[i] == i) {
            count++;
        }
    }

    return count;
}

const std::vector<MergeNode>& DSU::getMergeHistory() const {
    return mergeHistory;
}

int DSU::getComponentTreeNode(int vertex) {
    if (!trackHistory) {
        throw std::logic_error(
            "O historico de unioes nao foi habilitado."
        );
    }

    return componentTreeNode[find(vertex)];
}

bool DSU::isTrackingHistory() const {
    return trackHistory;
}