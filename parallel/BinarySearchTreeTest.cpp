// Create test cases for the BinarySearchTree class

#include <gtest/gtest.h>
#include "BinarySearchTree.h"

/* Test case for putting and getting nodes in the binary search tree */
/* Tree:     5
             / \
            3   7 */
TEST(BinarySearchTreeTest, PutAndGet) {
    BinarySearchTree<int, std::string> bst;
    bst.put(5, "five");
    bst.put(3, "three");
    bst.put(7, "seven");

    TreeNode<int, std::string>* node = bst.get(5);
    ASSERT_NE(node, nullptr);
    EXPECT_EQ(node->value, "five");

    node = bst.get(3);
    ASSERT_NE(node, nullptr);
    EXPECT_EQ(node->value, "three");

    node = bst.get(7);
    ASSERT_NE(node, nullptr);
    EXPECT_EQ(node->value, "seven");

    node = bst.get(10);
    EXPECT_EQ(node, nullptr); // Key 10 does not exist
}

/* Test case for range query in the binary search tree */
/* Tree:     5
             / \
            3   7
           / \ / \
          2  4 6  8 */
TEST(BinarySearchTreeTest, RangeQuery) {
    BinarySearchTree<int, std::string> bst;
    bst.put(5, "five");
    bst.put(3, "three");
    bst.put(7, "seven");
    bst.put(2, "two");
    bst.put(4, "four");
    bst.put(6, "six");
    bst.put(8, "eight");

    std::vector<std::pair<int, std::string>> result = bst.range(3, 7);
    
    std::vector<std::pair<int, std::string>> expected = {
        {3, "three"},
        {4, "four"},
        {5, "five"},
        {6, "six"},
        {7, "seven"}
    };

    EXPECT_EQ(result.size(), expected.size());
    for (size_t i = 0; i < result.size(); ++i) {
        EXPECT_EQ(result[i].first, expected[i].first);
        EXPECT_EQ(result[i].second, expected[i].second);
    }
}

/* Test case for deleting nodes in the binary search tree */
/* Tree:     5
             / \
            3   7
           / \ / \
          2  4 6  8 */
TEST(BinarySearchTreeTest, DeleteNode) {
    BinarySearchTree<int, std::string> bst;
    bst.put(5, "five");
    bst.put(3, "three");
    bst.put(7, "seven");

    // Delete a leaf node
    EXPECT_TRUE(bst.del(3));
    EXPECT_EQ(bst.get(3), nullptr);

    // Delete a node with one child
    EXPECT_TRUE(bst.del(7));
    EXPECT_EQ(bst.get(7), nullptr);

    // Delete the root node
    EXPECT_TRUE(bst.del(5));
    EXPECT_EQ(bst.get(5), nullptr);
}