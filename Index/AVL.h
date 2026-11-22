#pragma once

template <typename K , typename V>

class AVL
{


    struct Node
    {
        K key;
        V value;
        int height;
        Node* left , * right;

        Node(const K& k , const V& v)
        {
            key = k;
            value = v;
            height = 1;
            left = right = NULL;
        }
    };

    Node* root;
    int count;

    void inOrder(Node* r , void ( *visit )( V )) const
    {
        if ( r == NULL )
            return;
        inOrder(r->left , visit);
        visit(r->value);
        inOrder(r->right , visit);
    }

    void preOrder(Node* r , void ( *visit )( V )) const
    {
        if ( r == NULL )
            return;
        visit(r->value);
        preOrder(r->left , visit);
        preOrder(r->right , visit);
    }

    void removeNode(Node* r)
    {
        if ( r == NULL )
            return;
        removeNode(r->left);
        removeNode(r->right);
        delete r;
    }

    Node* add(Node* r , const K& k , const V& v , bool& added)
    {
        if ( r == NULL )
        {
            added = true;
            return new Node(k , v);
        }
        if ( r->key > k )
        {
            r->left = add(r->left , k , v , added);
        }
        else if ( r->key < k )
        {
            r->right = add(r->right , k , v , added);
        }
        else
            return r;
        return balance(r);
    }

    int getHeight(Node* r) const
    {
        return ( r ) ? r->height : 0;
    }

    void updateHeight(Node* r)
    {
        int l = getHeight(r->left);
        int rt = getHeight(r->right);
        r->height = ( l > rt ? l : rt ) + 1;
    }

    int getBalanceFactor(Node* r) const
    {
        return ( r ) ? getHeight(r->left) - getHeight(r->right) : 0;
    }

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

    Node* balance(Node* r)
    {
        updateHeight(r);
        if ( getBalanceFactor(r) == -2 )
        {
            if ( getBalanceFactor(r->right) > 0 )
            {
                r->right = rotateRight(r->right);
            }
            return rotateLeft(r);
        }
        if ( getBalanceFactor(r) == 2 )
        {
            if ( getBalanceFactor(r->left) < 0 )
            {
                r->left = rotateLeft(r->left);
            }
            return rotateRight(r);
        }
        return r;
    }

public:

    AVL()
    {
        root = NULL;
        count = 0;
    }

    ~AVL()
    {
        removeNode(root);
    }

    bool add(const K& k , const V& v)
    {
        bool added = false;
        root = add(root , k , v , added);
        if ( added )
            count++;
        return added;
    }

    V* find(const K& k) const
    {
        Node* cur = root;
        while ( cur )
        {
            if ( k < cur->key )
                cur = cur->left;
            else if ( k > cur->key )
                cur = cur->right;
            else
                return &cur->value;
        }
        return NULL;
    }

    int size() const
    {
        return count;
    }

    void printInOrder(void ( *visit )( V )) const
    {
        inOrder(root , visit);
    }

    void printPreOrder(void ( *visit )( V )) const
    {
        preOrder(root , visit);
    }
};
