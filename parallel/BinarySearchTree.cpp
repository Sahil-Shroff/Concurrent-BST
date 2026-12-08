#include "./BinarySearchTree.h"
#include <algorithm>
#include <queue>

using namespace std;

template<typename T, typename U>
BinarySearchTree<T, U>::BinarySearchTree() {
    root = NULL;
}

template<typename T, typename U>
bool BinarySearchTree<T, U>::get(T key, U& result) {
    treeLock.lock_shared()();
    if (root == NULL) {
        treeLock.unlock_shared()();
        result = U();
        return false;
    }

    TreeNode<T, U>* currentNode = root;
    currentNode->nodeLock.lock_shared()();
    treeLock.unlock_shared()();

    while (currentNode != NULL) {
        if (key == currentNode->key) {
            result = currentNode->value;
            currentNode->nodeLock.unlock_shared()();
            return true;
        } else if (key < currentNode->key && currentNode->leftChild != NULL) {
            TreeNode<T, U>* child = currentNode->leftChild;
            TreeNode<T, U>* parent = currentNode;
            // lock child first
            child->nodeLock.lock_shared()();
            currentNode = currentNode->leftChild;
            parent->nodeLock.unlock_shared()();
        } else if (key > currentNode->key && currentNode->rightChild != NULL) {
            TreeNode<T, U>* child = currentNode->rightChild;
            TreeNode<T, U>* parent = currentNode;
            // lock child first
            child->nodeLock.lock_shared()();
            currentNode = currentNode->rightChild;
            parent->nodeLock.unlock_shared()();
        } else {
            currentNode->nodeLock.unlock_shared()();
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
vector<pair<T, U>> BinarySearchTree<T, U>::range(T startKey, T endKey) {
    vector<pair<T, U>> result;
    if (endKey < startKey) {
        return result;
    }

    {
        queue<TreeNode<T, U>*> pending;
        vector<shared_lock<mutex>> locks;

        shared_lock<mutex> rootLock(treeLock);
        if (root == NULL) {
            return result;
        }

        locks.emplace_back(root->nodeLock);
        pending.push(root);
        rootLock.unlock();

        while (!pending.empty()) {
            TreeNode<T, U>* node = pending.front();
            pending.pop();

            if (startKey <= node->key && node->key <= endKey) {
                result.emplace_back(node->key, node->value);
            }

            // Lock each child while its parent still protects the pointer.
            if (startKey < node->key && node->leftChild != NULL) {
                locks.emplace_back(node->leftChild->nodeLock);
                pending.push(node->leftChild);
            }

            if (node->key < endKey && node->rightChild != NULL) {
                locks.emplace_back(node->rightChild->nodeLock);
                pending.push(node->rightChild);
            }
        }
    } // All node locks are released here.

    sort(result.begin(), result.end(),
         [](const pair<T, U>& a, const pair<T, U>& b) {
             return a.first < b.first;
         });
    return result;
}

template<typename T, typename U>
bool BinarySearchTree<T, U>::del(T key) {
    treeLock.lock();
    TreeNode<T, U>* currentNode = root;
    if (currentNode == NULL) {
        treeLock.unlock();
        return false;
    }

    TreeNode<T, U>* previous = NULL;
    currentNode->nodeLock.lock();

    while (true) {
        // At the root, treeLock protects the incoming pointer.
        auto& parentLock = (previous == NULL) ? treeLock : previous->nodeLock;

        if (key < currentNode->key && currentNode->leftChild != NULL) {
            TreeNode<T, U>* child = currentNode->leftChild;
            child->nodeLock.lock();
            parentLock.unlock();
            previous = currentNode;
            currentNode = child;
            continue;
        }

        if (key > currentNode->key && currentNode->rightChild != NULL) {
            TreeNode<T, U>* child = currentNode->rightChild;
            child->nodeLock.lock();
            parentLock.unlock();
            previous = currentNode;
            currentNode = child;
            continue;
        }

        if (key != currentNode->key) {
            currentNode->nodeLock.unlock();
            parentLock.unlock();
            return false;
        }

        // Zero or one child. For a leaf, successor is NULL.
        if (currentNode->leftChild == NULL || currentNode->rightChild == NULL) {
            TreeNode<T, U>* successor = currentNode->rightChild
                ? currentNode->rightChild
                : currentNode->leftChild;

            if (previous == NULL) {
                root = successor;
            } else if (previous->leftChild == currentNode) {
                previous->leftChild = successor;
            } else {
                previous->rightChild = successor;
            }

            // The tree now has the lifted child.
            currentNode->leftChild = NULL;
            currentNode->rightChild = NULL;
            currentNode->nodeLock.unlock();
            delete currentNode;
            parentLock.unlock();
            return true;
        }

        // Two children. Keep currentNode locked while replacing its key and value.
        parentLock.unlock();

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

        if (parent == currentNode) {
            parent->rightChild = successor->rightChild;
        } else {
            parent->leftChild = successor->rightChild;
        }

        // The successor's right child has been reattached above.
        successor->rightChild = NULL;
        successor->nodeLock.unlock();
        delete successor;

        if (parent != currentNode) {
            parent->nodeLock.unlock();
        }
        currentNode->nodeLock.unlock();
        return true;
    }
}