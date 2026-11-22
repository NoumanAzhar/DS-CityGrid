#pragma once

// Section 7.2: AVL<K,V> is the junction directory. Key is the junction ID, value is a Junction.
// Section 7.1: no STL containers or <algorithm>. Section 7.7: this class must not print anything,
// so traversals call a visitor function given by the engine.
template <typename K, typename V>
class AVL
{
private:
	struct Node
	{
		K key;
		V value;
		int height;
		Node* left;
		Node* right;

		// Section 7.2: height of a leaf is 1.
		Node(const K& k, const V& v) : key(k), value(v), height(1), left(nullptr), right(nullptr) {}
	};

	Node* root;
	int count;

	// Section 7.2: height of an empty subtree is 0.
	int height(Node* n) const { return n ? n->height : 0; }

	// Section 7.2: each node stores its height; only the changed node is recomputed
	// (recomputing the whole tree is not allowed).
	void updateHeight(Node* n)
	{
		int l = height(n->left);
		int r = height(n->right);
		n->height = 1 + (l > r ? l : r);
	}

	// Section 7.2: balance factor = height(left) - height(right).
	int balanceFactor(Node* n) const { return height(n->left) - height(n->right); }

	// Section 7.2: single right rotation, used for LL and as the second step of LR.
	Node* rotateRight(Node* y)
	{
		Node* x = y->left;
		y->left = x->right;
		x->right = y;
		updateHeight(y);
		updateHeight(x);
		return x;
	}

	// Section 7.2: single left rotation, used for RR and as the second step of RL.
	Node* rotateLeft(Node* x)
	{
		Node* y = x->right;
		x->right = y->left;
		y->left = x;
		updateHeight(x);
		updateHeight(y);
		return y;
	}

	// Section 7.2: update height, and if |balance factor| = 2 fix it with LL, RR, LR or RL.
	Node* rebalance(Node* n)
	{
		updateHeight(n);
		int bf = balanceFactor(n);
		if (bf > 1)
		{
			if (balanceFactor(n->left) < 0)
				n->left = rotateLeft(n->left);
			return rotateRight(n);
		}
		if (bf < -1)
		{
			if (balanceFactor(n->right) > 0)
				n->right = rotateRight(n->right);
			return rotateLeft(n);
		}
		return n;
	}

	// Section 7.2: after insertion walk back up the insertion path, updating heights and rebalancing.
	// Section 7.6: O(log n). A duplicate key changes nothing (inserted stays false).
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
		else
			return n;
		return rebalance(n);
	}

	// Section 7.2: in-order traversal (ascending ID), used by CITY_LIST.
	void inorder(Node* n, void (*visit)(V)) const
	{
		if (!n)
			return;
		inorder(n->left, visit);
		visit(n->value);
		inorder(n->right, visit);
	}

	// Section 7.2: pre-order traversal, used by CITY_PREORDER to check rotations.
	void preorder(Node* n, void (*visit)(V)) const
	{
		if (!n)
			return;
		visit(n->value);
		preorder(n->left, visit);
		preorder(n->right, visit);
	}

	// Section 7.7: free all memory (post-order delete).
	void destroy(Node* n)
	{
		if (!n)
			return;
		destroy(n->left);
		destroy(n->right);
		delete n;
	}

public:
	// Empty tree: CITY_LIST and CITY_PREORDER must work on it (Section 12).
	AVL() : root(nullptr), count(0) {}

	// Section 7.7: destructor frees every node.
	~AVL() { destroy(root); }

	// Section 5 CITY_ADD / Section 7.6: O(log n). Returns false for a duplicate ID.
	bool insert(const K& key, const V& value)
	{
		bool inserted = false;
		root = insert(root, key, value, inserted);
		if (inserted)
			count++;
		return inserted;
	}

	// Section 5 CITY_FIND / Section 7.6: O(log n). Returns nullptr when missing.
	V* find(const K& key) const
	{
		Node* cur = root;
		while (cur)
		{
			if (key < cur->key)
				cur = cur->left;
			else if (key > cur->key)
				cur = cur->right;
			else
				return &cur->value;
		}
		return nullptr;
	}

	// Section 5 CITY_LIST needs the count first ("JUNCTIONS <count>").
	int size() const { return count; }

	// Section 5 CITY_LIST / Section 7.6: O(n).
	void inorder(void (*visit)(V)) const { inorder(root, visit); }

	// Section 5 CITY_PREORDER / Section 7.6: O(n).
	void preorder(void (*visit)(V)) const { preorder(root, visit); }
};
