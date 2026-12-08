#include "./BinarySearchTree.h"

using namespace std;

template<typename T, typename U>
BinarySearchTree<T, U>::BinarySearchTree() {
    root = NULL;
}

template<typename T, typename U>
TreeNode<T, U>* BinarySearchTree<T, U>::get(T key) {
    treeLock.lock();
    if (root == NULL) {
        treeLock.unlock();
        return NULL;
    }

    TreeNode<T, U>* currentNode = root;
    currentNode->nodeLock.lock();
    treeLock.unlock();

    while (currentNode != NULL) {
        if (key == currentNode->key) {
            TreeNode<T, U>* result = currentNode;
            currentNode->nodeLock.unlock();
            return result;
        } else if (key < currentNode->key && currentNode->leftChild != NULL) {
            TreeNode<T, U>* child = currentNode->leftChild;
            TreeNode<T, U>* parent = currentNode;
            // lock child first
            child->nodeLock.lock();
            currentNode = currentNode->leftChild;
            parent->nodeLock.unlock();
        } else if (key > currentNode->key && currentNode->rightChild != NULL) {
            TreeNode<T, U>* child = currentNode->rightChild;
            TreeNode<T, U>* parent = currentNode;
            // lock child first
            child->nodeLock.lock();
            currentNode = currentNode->rightChild;
            parent->nodeLock.unlock();
        } else {
            currentNode->nodeLock.unlock();
            return NULL;
        }
    }
    return NULL;
}

template<typename T, typename U>
bool BinarySearchTree<T, U>::put(T key, U value) {
    treeLock.lock();
    if (root == NULL) {
        root = new TreeNode<T, U>(key, value);
        treeLock.unlock();
        return true;
    }
    
    TreeNode<T, U>* currentNode = root;
    currentNode->nodeLock.lock();
    treeLock.unlock();

    while (currentNode != NULL) {
        if (key == currentNode->key) {
            currentNode->value = value;
            currentNode->nodeLock.unlock();
            return true;
        } else if (key < currentNode->key) {
            if (currentNode->leftChild == NULL) {
                TreeNode<T, U>* parent = currentNode;
                TreeNode<T, U>* child = new TreeNode<T, U>(key, value);
                child->nodeLock.lock();
                parent->leftChild = child;
                parent->nodeLock.unlock();
                child->nodeLock.unlock();
                return true;
            } else {
                TreeNode<T, U>* child = currentNode->leftChild;
                TreeNode<T, U>* parent = currentNode;
                // lock child first
                child->nodeLock.lock();
                currentNode = currentNode->leftChild;
                parent->nodeLock.unlock();
            }
        } else {
            if (currentNode->rightChild == NULL) {
                TreeNode<T, U>* parent = currentNode;
                TreeNode<T, U>* child = new TreeNode<T, U>(key, value);
                child->nodeLock.lock();
                parent->rightChild = child;
                parent->nodeLock.unlock();
                child->nodeLock.unlock();
                return true;
            } else {
                TreeNode<T, U>* child = currentNode->rightChild;
                TreeNode<T, U>* parent = currentNode;
                // lock child first
                child->nodeLock.lock();
                currentNode = currentNode->rightChild;
                parent->nodeLock.unlock();
            }
        }
    }

    return false;
}

template<typename T, typename U>
void BinarySearchTree<T, U>::rangeUtility(TreeNode<T, U>* currentNode,
     T startKey, T endKey, vector<pair<T, U>>& result) {
    treeLock.lock();
    if (currentNode == NULL) {
        treeLock.unlock();
        return;
    }
    currentNode->nodeLock.lock();
    treeLock.unlock();

    if (currentNode->key >= startKey && currentNode->key <= endKey) {
        rangeUtility(currentNode->leftChild, startKey, endKey, result);
        result.push_back(make_pair(currentNode->key, currentNode->value));
        rangeUtility(currentNode->rightChild, startKey, endKey, result);
    } else if (currentNode->key < startKey) {
        rangeUtility(currentNode->rightChild, startKey, endKey, result);
    } else {
        rangeUtility(currentNode->leftChild, startKey, endKey, result);
    }
    currentNode->nodeLock.unlock();
}

template<typename T, typename U>
vector<pair<T, U>> BinarySearchTree<T, U>::range(T startKey, T endKey) {
    vector<pair<T, U>> result;
    rangeUtility(root, startKey, endKey, result);
    return result;
}

template<typename T, typename U>
bool BinarySearchTree<T, U>::delUtility(TreeNode<T, U>*& node, T key) {
    treeLock.lock();
    if (root == NULL) {
        treeLock.unlock();
        return false;
    }

    node->nodeLock.lock();
    treeLock.unlock();

    if (node == NULL) {
        node->nodeLock.unlock();
        return false;
    }

    if (key < node->key) {
        TreeNode<T, U>* child = node->leftChild;
        node->nodeLock.unlock();
        return delUtility(node->leftChild, key);
    }
    if (key > node->key) {
        TreeNode<T, U>* child = node->rightChild;
        node->nodeLock.unlock();
        return delUtility(node->rightChild, key);
    }

    if (node->leftChild == NULL) {
        TreeNode<T, U>* child = node->rightChild;
        node->nodeLock.unlock();
        delete node;
        node = child;
        return true;
    }
    if (node->rightChild == NULL) {
        TreeNode<T, U>* child = node->leftChild;
        node->nodeLock.unlock();
        delete node;
        node = child;
        return true;
    }

    TreeNode<T, U>* successor = node->rightChild;
    successor->nodeLock.lock();
    node->nodeLock.unlock();
    while (successor->leftChild != NULL) {
        TreeNode<T, U>* parent = successor;
        successor = successor->leftChild;
        successor->nodeLock.lock();
        parent->nodeLock.unlock();

    }
    
    node->key = successor->key;
    node->value = successor->value;

    successor->nodeLock.unlock();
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