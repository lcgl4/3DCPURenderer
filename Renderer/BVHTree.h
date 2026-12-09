#pragma once
#include "Entity.h"

struct Node {
    uint32_t id;
    AABB box;
    Node* left;
    Node* right;
    Node(uint32_t sid, AABB sbox) : id(sid), box(sbox), left(nullptr), right(nullptr) {}
};

class BVHTree
{
public:
    BVHTree();
    ~BVHTree();
    void clearTree();
    void build(const std::vector<Node*>& n);
    Node* buildBVHRecursive(const std::vector<Node*>& sortedNodes, size_t first, size_t last);
    const std::vector<Node>& getTreeNodes();
private:
    std::vector<Node> treeNodes;
    Node* root;
};

