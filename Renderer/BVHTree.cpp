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
    visible.reserve(treeNodes.size());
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

const std::vector<Node*>& BVHTree::returnObjectsInFrustum(const FrustumPlanes& fp)
{
    visible.clear();

    if (AABBFrustumTest(fp, root->box) == Inside) {
        visible.push_back(root);

        pushAllLeaves(root);
    }
    else if (AABBFrustumTest(fp, root->box) == Intersecting) {
        visible.push_back(root);

        frustumCullingTraverse(fp, root->left);
        frustumCullingTraverse(fp, root->right);
    }

    return visible;
}

void BVHTree::pushAllLeaves(Node* p)
{
    if (p == nullptr) return;
    visible.push_back(p);
    pushAllLeaves(p->left);
    pushAllLeaves(p->right);
}

void BVHTree::frustumCullingTraverse(const FrustumPlanes& fp, Node* p)
{
    FClippingOutcome out = AABBFrustumTest(fp, p->box);
    if (p->isALeaf()) {
        if (out == Inside) {
            visible.push_back(p);
        }
        else if (out == Intersecting) {
            visible.push_back(p);//later change to cluster checking if it has them
        }
    }
    else if (out == Inside) {
        pushAllLeaves(p);
    }
    else if (out == Intersecting) {
        visible.push_back(p);
        frustumCullingTraverse(fp, p->left);
        frustumCullingTraverse(fp, p->right);
    }

}
