#pragma once

#include <cstddef>
#include <shared_mutex>

using namespace std;

template<typename T, typename U>
class TreeNode {
    public:
        shared_mutex nodeLock;
        TreeNode(T key, U value);

        ~TreeNode() {
            delete leftChild;
            delete rightChild;
        }

        T key;
        U value;

        TreeNode* leftChild = NULL;
        TreeNode* rightChild = NULL;
};

#include "TreeNode.cpp"