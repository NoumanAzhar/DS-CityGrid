#pragma once

template <typename K, typename V>

class BST
{
private:


	struct Node
	{
		K key;
		V value;
		Node* left;
		Node* right;
		Node(const K& k, const V& v) 
		{
			key = k;
			value = v;
			left = nullptr;
			right = nullptr;
		}
	};

	Node* root;
	int count;

	Node* insert(Node* n, const K& key, const V& value, bool& inserted)
	{
		if (!n)
		{
			inserted = true;
			return new Node(key, value);
		}
		if (key < n->key)
			n->left = insert(n->left, key, value, inserted);
		else if (key > n->key)
			n->right = insert(n->right, key, value, inserted);
		return n;
	}

	Node* detachMin(Node* n)
	{
		if (!n->left)
		{
			Node* r = n->right;
			delete n;
			return r;
		}
		n->left = detachMin(n->left);
		return n;
	}

	Node* remove(Node* n, const K& key, bool& removed)
	{
		if (!n)
			return nullptr;
		if (key < n->key)
			n->left = remove(n->left, key, removed);
		else if (key > n->key)
			n->right = remove(n->right, key, removed);
		else
		{
			removed = true;
			if (!n->left)
			{
				Node* r = n->right;
				delete n->value;
				delete n;
				return r;
			}
			if (!n->right)
			{
				Node* l = n->left;
				delete n->value;
				delete n;
				return l;
			}
			Node* s = n->right;
			while (s->left)
				s = s->left;
			delete n->value;
			n->key = s->key;
			n->value = s->value;
			n->right = detachMin(n->right);
		}
		return n;
	}

	void inorder(Node* n, void (*visit)(V)) const
	{
		if (!n)
			return;
		inorder(n->left, visit);
		visit(n->value);
		inorder(n->right, visit);
	}

	void preorder(Node* n, void (*visit)(V)) const
	{
		if (!n)
			return;
		visit(n->value);
		preorder(n->left, visit);
		preorder(n->right, visit);
	}

	void destroy(Node* n)
	{
		if (!n)
			return;
		destroy(n->left);
		destroy(n->right);
		delete n->value;
		delete n;
	}

public:
	BST() 
	{
		root = nullptr;
		count = 0;
	}

	~BST() 
	{
		destroy(root);
	}

	bool insert(const K& key, const V& value)
	{
		bool inserted = false;
		root = insert(root, key, value, inserted);
		if (inserted)
			count++;
		return inserted;
	}

	bool remove(const K& key)
	{
		bool removed = false;
		root = remove(root, key, removed);
		if (removed)
			count--;
		return removed;
	}

	int size() const 
	{
		return count;
	}

	void inorder(void (*visit)(V)) const 
	{
		inorder(root, visit); 
	}

	void preorder(void (*visit)(V)) const 
	{
		preorder(root, visit);
	}
};
