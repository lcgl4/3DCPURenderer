#include "BVHTree.h"

BVHTree::BVHTree()
{
	root = nullptr;
}

BVHTree::~BVHTree()
{
    clearTree();
}

void BVHTree::clearTree()
{
    treeNodes.clear();
    root = nullptr;
}

void BVHTree::build(const std::vector<Node*>& n)
{
    clearTree();
    if (n.empty()) {
        return;
    }

    size_t leafCount = n.size();
    treeNodes.reserve(2 * leafCount);

    root = buildBVHRecursive(n, 0, leafCount);
}

Node* BVHTree::buildBVHRecursive(const std::vector<Node*>& sortedNodes, size_t first, size_t last)
{
    if (last - first == 1) {
        treeNodes.push_back(*sortedNodes[first]);
        Node* leafPtr = &treeNodes.back();
        leafPtr->left = nullptr;
        leafPtr->right = nullptr;
        return leafPtr;
    }

    size_t parentIdx = treeNodes.size();
    treeNodes.emplace_back(0, AABB{});

    size_t mid = first + (last - first) / 2;
    Node* leftChild = buildBVHRecursive(sortedNodes, first, mid);
    Node* rightChild = buildBVHRecursive(sortedNodes, mid, last);

    treeNodes[parentIdx].left = leftChild;
    treeNodes[parentIdx].right = rightChild;
    treeNodes[parentIdx].box = mergeAABB(leftChild->box, rightChild->box);

    return &treeNodes[parentIdx];
}

const std::vector<Node>& BVHTree::getTreeNodes()
{
    return treeNodes;
}
