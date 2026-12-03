#ifndef MERGE_NODE_HPP
#define MERGE_NODE_HPP

struct MergeNode {
    int left;
    int right;
    double weight;

    MergeNode(int left, int right, double weight)
        : left(left), right(right), weight(weight) {}
};

#endif