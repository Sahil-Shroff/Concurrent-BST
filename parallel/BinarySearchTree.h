#pragma once

#include "./TreeNode.h"
#include <vector>

using namespace std;

template<typename T, typename U>
class BinarySearchTree {
    mutex treeLock;

    void rangeUtility(TreeNode<T, U>* currentKey, T startKey, T endKey, vector<pair<T, U>>& result);
    bool delUtility(TreeNode<T, U>*& node, T key);
    public:
        BinarySearchTree();

        TreeNode<T, U>* root = NULL;

        bool get(T key, U& result);
        bool put(T key, U value);
        vector<pair<T, U>> range(T startKey, T endKey);
        bool del(T key);

};

#include "BinarySearchTree.cpp"