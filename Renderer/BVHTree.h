#pragma once
#include "Entity.h"
#define NO_INSTANCE -1

struct instancePointer {
    Entity* model;
    int instInd;
    std::vector <int> visCl;
    instancePointer() : model(nullptr), instInd(NO_INSTANCE) {}
    instancePointer(Entity* m, int i) : model(m), instInd(i) {
        visCl.reserve(m->getClustersCount());
    }
};

struct Node {
    uint32_t id;
    AABB box;
    Node* left;
    Node* right;
    instancePointer p;
    Node(uint32_t sid, AABB sbox) : id(sid), box(sbox), left(nullptr), right(nullptr), p() {}
    Node(uint32_t sid, AABB sbox, Entity* model, int instInd) : id(sid), box(sbox), left(nullptr), right(nullptr), p(model, instInd) {}
    bool isALeaf() { return p.model != nullptr; }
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
    const std::vector<Node*>& returnObjectsInFrustum(const FrustumPlanes& fp);
private:
    void pushAllLeaves(Node* p);
    void frustumCullingTraverse(const FrustumPlanes& fp, Node* p);
    std::vector<Node> treeNodes;
    std::vector<Node*> visible;
    Node* root;
};

