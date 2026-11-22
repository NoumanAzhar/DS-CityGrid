#pragma once

// Section 7.2: AVL<K,V> is the junction directory. Key is the junction ID, value is a Junction.
// Section 7.1: no STL containers or <algorithm>. Section 7.7: this class must not print anything,
// so traversals call a visitor function given by the engine.
template <typename K, typename V>
class AVL
{
    struct Node
    {
        K key;
        V value;
        int height;
        Node* left, * right;

        // Section 7.2: height of a leaf is 1.
        Node(const K& k, const V& v)
        {
            key = k;
            value = v;
            height = 1;
            left = right = NULL;
        }
    };

    Node* root;
    int count;

    // Section 7.2: in-order traversal (ascending ID), used by CITY_LIST.
    void inOrder(Node* r, void (*visit)(V)) const
    {
        if (r == NULL) return;
        inOrder(r->left, visit);
        visit(r->value);
        inOrder(r->right, visit);
    }

    // Section 7.2: pre-order traversal, used by CITY_PREORDER to check rotations.
    void preOrder(Node* r, void (*visit)(V)) const
    {
        if (r == NULL) return;
        visit(r->value);
        preOrder(r->left, visit);
        preOrder(r->right, visit);
    }

    // Section 7.7: free all memory before exit.
    void removeNode(Node* r)
    {
        if (r == NULL) return;
        removeNode(r->left);
        removeNode(r->right);
        delete r;
    }

    // Section 7.2: after insertion walk back up the insertion path, updating heights and rebalancing.
    // Section 7.6: O(log n). A duplicate key changes nothing (added stays false).
    Node* add(Node* r, const K& k, const V& v, bool& added)
    {
        if (r == NULL)
        {
            added = true;
            return new Node(k, v);
        }
        if (r->key > k)
        {
            r->left = add(r->left, k, v, added);
        }
        else if (r->key < k)
        {
            r->right = add(r->right, k, v, added);
        }
        else
        {
            return r;
        }
        return balance(r);
    }

    // Section 7.2: height of an empty subtree is 0.
    int getHeight(Node* r) const
    {
        return (r) ? r->height : 0;
    }

    // Section 7.2: each node stores its height; only the changed node is recomputed.
    void updateHeight(Node* r)
    {
        int l = getHeight(r->left);
        int rt = getHeight(r->right);
        r->height = (l > rt ? l : rt) + 1;
    }

    // Section 7.2: balance factor = height(left) - height(right).
    int getBalanceFactor(Node* r) const
    {
        return (r) ? getHeight(r->left) - getHeight(r->right) : 0;
    }

    // Section 7.2: single left rotation, used for RR and as the second step of RL.
    Node* rotateLeft(Node* k)
    {
        Node* y = k->right;
        Node* temp = y->left;

        y->left = k;
        k->right = temp;

        updateHeight(k);
        updateHeight(y);
        return y;
    }

    // Section 7.2: single right rotation, used for LL and as the second step of LR.
    Node* rotateRight(Node* k)
    {
        Node* y = k->left;
        Node* temp = y->right;

        y->right = k;
        k->left = temp;

        updateHeight(k);
        updateHeight(y);
        return y;
    }

    // Section 7.2: update height, and if |balance factor| = 2 fix it with LL, RR, LR or RL.
    Node* balance(Node* r)
    {
        updateHeight(r);
        if (getBalanceFactor(r) == -2)
        {
            if (getBalanceFactor(r->right) > 0)
            {
                r->right = rotateRight(r->right);
            }
            return rotateLeft(r);
        }
        if (getBalanceFactor(r) == 2)
        {
            if (getBalanceFactor(r->left) < 0)
            {
                r->left = rotateLeft(r->left);
            }
            return rotateRight(r);
        }
        return r;
    }

public:
    // Empty tree: CITY_LIST and CITY_PREORDER must work on it (Section 12).
    AVL()
    {
        root = NULL;
        count = 0;
    }

    // Section 7.7: destructor frees every node.
    ~AVL()
    {
        removeNode(root);
    }

    // Section 5 CITY_ADD / Section 7.6: O(log n). Returns false for a duplicate ID.
    bool add(const K& k, const V& v)
    {
        bool added = false;
        root = add(root, k, v, added);
        if (added)
            count++;
        return added;
    }

    // Section 5 CITY_FIND / Section 7.6: O(log n). Returns NULL when missing.
    V* find(const K& k) const
    {
        Node* cur = root;
        while (cur)
        {
            if (k < cur->key)
                cur = cur->left;
            else if (k > cur->key)
                cur = cur->right;
            else
                return &cur->value;
        }
        return NULL;
    }

    // Section 5 CITY_LIST needs the count first ("JUNCTIONS <count>").
    int size() const
    {
        return count;
    }

    // Section 5 CITY_LIST / Section 7.6: O(n).
    void printInOrder(void (*visit)(V)) const
    {
        inOrder(root, visit);
    }

    // Section 5 CITY_PREORDER / Section 7.6: O(n).
    void printPreOrder(void (*visit)(V)) const
    {
        preOrder(root, visit);
    }
};
