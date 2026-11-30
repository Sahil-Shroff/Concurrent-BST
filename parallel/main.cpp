#include "./BinarySearchTree.h"
#include <iostream>
#include <vector>
#include <string>

using namespace std;

int main() {
    // Create a binary search tree
    BinarySearchTree<int, string> bst;

    // Insert nodes into the binary search tree
    /* Tree:     5
                 / \
                3   7
               / \ / \
              2  4 6  8 */
    bst.put(5, "five");
    bst.put(3, "three");
    bst.put(7, "seven");
    bst.put(2, "two");
    bst.put(4, "four");
    bst.put(6, "six");
    bst.put(8, "eight");

    // Perform a range query
    vector<pair<int, string>> result = bst.range(3, 7);

    // Print the results of the range query
    for (const auto& pair : result) {
        cout << pair.first << ": " << pair.second << endl;
    }

    bst.del(5); // Delete the root node

    for (const auto& pair : bst.range(1, 10)) {
        cout << pair.first << ": " << pair.second << endl;
    }

    return 0;
}