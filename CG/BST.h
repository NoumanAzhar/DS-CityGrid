#pragma once

// Section 7.3: BST<K,V> is the incident registry. Key is the incident ID, V is Incident*.
// Plain BST, no balancing. The BST OWNS the objects: it deletes them when an incident is closed
// and in the destructor. Section 7.7: this class must not print anything.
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
		Node(const K& k, const V& v) : key(k), value(v), left(nullptr), right(nullptr) {}
	};

	Node* root;
	int count;

	// Section 5 INC_REPORT: insert by ID, no balancing. A duplicate key changes nothing.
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

	// Section 7.3: remove the minimum node of a subtree WITHOUT deleting its value,
	// because that pointer has been moved into the node being deleted.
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

	// Section 7.3: standard three deletion cases (leaf, one child, two children using the
	// in-order successor). In the two-children case the successor's pointer is moved into
	// this node and the successor node is removed; the Incident object is never copied.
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

	// Section 5 INC_LIST: in-order traversal (ascending ID).
	void inorder(Node* n, void (*visit)(V)) const
	{
		if (!n)
			return;
		inorder(n->left, visit);
		visit(n->value);
		inorder(n->right, visit);
	}

	// Section 5 INC_PREORDER: pre-order traversal, used to check deletion.
	void preorder(Node* n, void (*visit)(V)) const
	{
		if (!n)
			return;
		visit(n->value);
		preorder(n->left, visit);
		preorder(n->right, visit);
	}

	// Section 7.7: free every node AND the Incident it owns.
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
	// Empty tree: INC_LIST and INC_PREORDER must work on it (Section 12).
	BST() : root(nullptr), count(0) {}

	// Section 4 / 7.7: the BST owns the incidents, so it frees them on exit.
	~BST() { destroy(root); }

	// Section 5 INC_REPORT / Section 7.6: O(h). Returns false for a duplicate ID.
	bool insert(const K& key, const V& value)
	{
		bool inserted = false;
		root = insert(root, key, value, inserted);
		if (inserted)
			count++;
		return inserted;
	}

	// Section 4: closing permanently removes the incident from the BST and frees its memory.
	// Section 7.6: O(h). Returns false if the key is missing.
	bool remove(const K& key)
	{
		bool removed = false;
		root = remove(root, key, removed);
		if (removed)
			count--;
		return removed;
	}

	// Section 5 INC_LIST needs the count first ("INCIDENTS <count>").
	int size() const { return count; }

	// Section 5 INC_LIST / Section 7.6: O(n).
	void inorder(void (*visit)(V)) const { inorder(root, visit); }

	// Section 5 INC_PREORDER / Section 7.6: O(n).
	void preorder(void (*visit)(V)) const { preorder(root, visit); }
};
