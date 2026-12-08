#pragma once

#include "./TreeNode.h"
#include <shared_mutex>
#include <utility>
#include <vector>

using namespace std;

template<typename T, typename U>
class BinarySearchTree {
    shared_mutex treeLock;

    void rangeUtility(TreeNode<T, U>* currentKey, T startKey, T endKey,
                      vector<pair<T, U>>& result);

    public:
        BinarySearchTree();

        ~BinarySearchTree() {
            delete root;
        }

        TreeNode<T, U>* root = NULL;

        bool get(T key, U& result);
        bool put(T key, U value);
        vector<pair<T, U>> range(T startKey, T endKey);
        bool del(T key);
};

#include "BinarySearchTree.cpp"