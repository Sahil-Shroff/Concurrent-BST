#pragma once

#include "./TreeNode.h"
#include <vector>

template<typename T, typename U>
class BinarySearchTree {

    void rangeUtility(TreeNode<T, U>* currentKey, T startKey, T endKey, std::vector<std::pair<T, U>>& result);
    bool delUtility(TreeNode<T, U>*& node, T key);
    public:
        BinarySearchTree();

        TreeNode<T, U>* root = NULL;

        TreeNode<T, U>* get(T key);
        bool put(T key, U value);
        std::vector<std::pair<T, U>> range(T startKey, T endKey);
        bool del(T key);

};

#include "BinarySearchTree.cpp"