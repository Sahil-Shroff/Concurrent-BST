#pragma once

#include <cstddef>

template<typename T, typename U>
class TreeNode {
    public:
        TreeNode(T key, U value);
        T key;
        U value;

        TreeNode* leftChild = NULL;
        TreeNode* rightChild = NULL;
};

#include "TreeNode.cpp"