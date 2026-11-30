#include "./BinarySearchTree.h"

template<typename T, typename U>
BinarySearchTree<T, U>::BinarySearchTree() {
    root = NULL;
}

template<typename T, typename U>
TreeNode<T, U>* BinarySearchTree<T, U>::get(T key) {
    TreeNode<T, U>* currentNode = root;
    while (currentNode != NULL) {
        if (key == currentNode->key) {
            return currentNode;
        } else if (key < currentNode->key) {
            currentNode = currentNode->leftChild;
        } else {
            currentNode = currentNode->rightChild;
        }
    }
    return NULL;
}

template<typename T, typename U>
bool BinarySearchTree<T, U>::put(T key, U value) {
    if (root == NULL) {
        root = new TreeNode<T, U>(key, value);
        return true;
    }

    TreeNode<T, U>* currentNode = root;
    while (currentNode != NULL) {
        if (key == currentNode->key) {
            currentNode->value = value;
            return true;
        } else if (key < currentNode->key) {
            if (currentNode->leftChild == NULL) {
                currentNode->leftChild = new TreeNode<T, U>(key, value);
                return true;
            }
            currentNode = currentNode->leftChild;
        } else {
            if (currentNode->rightChild == NULL) {
                currentNode->rightChild = new TreeNode<T, U>(key, value);
                return true;
            }
            currentNode = currentNode->rightChild;
        }

}
    return false;
}

template<typename T, typename U>
void BinarySearchTree<T, U>::rangeUtility(TreeNode<T, U>* currentNode, T startKey, T endKey, std::vector<std::pair<T, U>>& result) {
    if (currentNode == NULL) return;
    if (currentNode->key >= startKey && currentNode->key <= endKey) {
        rangeUtility(currentNode->leftChild, startKey, endKey, result);
        result.push_back(std::make_pair(currentNode->key, currentNode->value));
        rangeUtility(currentNode->rightChild, startKey, endKey, result);
    } else if (currentNode->key < startKey) {
        rangeUtility(currentNode->rightChild, startKey, endKey, result);
    } else {
        rangeUtility(currentNode->leftChild, startKey, endKey, result);
    }
}

template<typename T, typename U>
std::vector<std::pair<T, U>> BinarySearchTree<T, U>::range(T startKey, T endKey) {
    std::vector<std::pair<T, U>> result;
    rangeUtility(root, startKey, endKey, result);
    return result;
}

template<typename T, typename U>
bool BinarySearchTree<T, U>::delUtility(TreeNode<T, U>*& node, T key) {
    if (node == NULL) {
        return false;
    }

    if (key < node->key) {
        return delUtility(node->leftChild, key);
    }
    if (key > node->key) {
        return delUtility(node->rightChild, key);
    }

    if (node->leftChild == NULL) {
        TreeNode<T, U>* child = node->rightChild;
        delete node;
        node = child;
        return true;
    }
    if (node->rightChild == NULL) {
        TreeNode<T, U>* child = node->leftChild;
        delete node;
        node = child;
        return true;
    }

    TreeNode<T, U>* successor = node->rightChild;
    while (successor->leftChild != NULL) {
        successor = successor->leftChild;
    }

    node->key = successor->key;
    node->value = successor->value;
    return delUtility(node->rightChild, successor->key);
}

template<typename T, typename U>
bool BinarySearchTree<T, U>::del(T key) {
    // Reject keys that are not in the tree
    if (get(key) == NULL) {
        return false;
    }

    return delUtility(root, key);
}