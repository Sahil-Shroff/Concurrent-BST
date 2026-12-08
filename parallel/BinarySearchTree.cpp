#include "./BinarySearchTree.h"

using namespace std;

template<typename T, typename U>
BinarySearchTree<T, U>::BinarySearchTree() {
    root = NULL;
}

template<typename T, typename U>
bool BinarySearchTree<T, U>::get(T key, U& result) {
    treeLock.lock();
    if (root == NULL) {
        treeLock.unlock();
        result = U();
        return false;
    }

    TreeNode<T, U>* currentNode = root;
    currentNode->nodeLock.lock();
    treeLock.unlock();

    while (currentNode != NULL) {
        if (key == currentNode->key) {
            result = currentNode->value;
            currentNode->nodeLock.unlock();
            return true;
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
            result = U();
            return false;
        }
    }
    result = U();
    return false;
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

    TreeNode<T, U>* currentNode = node;
    while (currentNode != NULL) {
        if (key < currentNode->key && currentNode->leftChild != NULL) {
            TreeNode<T, U>* child = currentNode->leftChild;
            child->nodeLock.lock();
            currentNode->nodeLock.unlock();
            currentNode = child;
            continue;
        }
        if (key > currentNode->key && currentNode->rightChild != NULL) {
            TreeNode<T, U>* child = currentNode->rightChild;
            child->nodeLock.lock();
            currentNode->nodeLock.unlock();
            currentNode = child;
            continue;
        }

        if (key != currentNode->key) {
            currentNode->nodeLock.unlock();
            return false;
        }

        if (currentNode->leftChild == NULL && currentNode->rightChild == NULL) {
            currentNode->nodeLock.unlock();
            delete currentNode;
            return true;
        }

        if (currentNode->leftChild == NULL || currentNode->rightChild == NULL) {
            TreeNode<T, U>* successor = currentNode->rightChild ? currentNode->rightChild : currentNode->leftChild;
            currentNode = successor;
            currentNode->nodeLock.unlock();
            delete currentNode;
            return true;
        }

        TreeNode<T, U>* parent = currentNode;
        TreeNode<T, U>* successor = currentNode->rightChild;
        successor->nodeLock.lock();

        while (successor->leftChild != NULL) {
            TreeNode<T, U>* child = successor->leftChild;
            child->nodeLock.lock();

            if (parent != currentNode) {
                parent->nodeLock.unlock();
            }
            parent = successor;
            successor = child;
        }

        currentNode->key = successor->key;
        currentNode->value = successor->value;

        // The successor has no left child. Its right child takes its place.
        if (parent == currentNode) {
            parent->rightChild = successor->rightChild;
        } else {
            parent->leftChild = successor->rightChild;
        }

        successor->nodeLock.unlock();
        delete successor;

        if (parent != currentNode) {
            parent->nodeLock.unlock();
        }
        currentNode->nodeLock.unlock();
        return true;
    }
}

template<typename T, typename U>
bool BinarySearchTree<T, U>::del(T key) {
    return delUtility(root, key);
}