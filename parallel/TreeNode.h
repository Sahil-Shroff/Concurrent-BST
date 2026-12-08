#pragma once

#include <cstddef>
#include <mutex>

using namespace std;

template<typename T, typename U>
class TreeNode {
    public:
        mutex nodeLock;
        TreeNode(T key, U value);
        T key;
        U value;

        TreeNode* leftChild = NULL;
        TreeNode* rightChild = NULL;
};

#include "TreeNode.cpp"