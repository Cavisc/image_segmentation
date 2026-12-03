#ifndef DSU_HPP
#define DSU_HPP

#include "MergeNode.hpp"

#include <vector>

class DSU {
private:
    std::vector<int> parent;
    std::vector<int> rank;
    std::vector<int> componentSize;

    bool trackHistory;
    std::vector<int> componentTreeNode;
    std::vector<MergeNode> mergeHistory;

    bool uniteInternal(int a, int b, bool record, double weight);

public:
    explicit DSU(int n, bool trackHistory = false);

    int find(int vertex);

    bool unite(int a, int b);
    bool unite(int a, int b, double weight);

    bool connected(int a, int b);

    int getComponentSize(int vertex);
    int getComponentCount() const;

    // Novos métodos
    const std::vector<MergeNode>& getMergeHistory() const;
    int getComponentTreeNode(int vertex);
    bool isTrackingHistory() const;
};

#endif