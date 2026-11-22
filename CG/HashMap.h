#pragma once

// Section 7.4: HashMap<K,V> is the incident lookup table. Key is the incident ID (int), V is Incident*.
// It holds exactly the active incidents and never copies or deletes the Incident objects.
// Collision method: separate chaining (own linked list per bucket). Section 7.7: no printing.
template <typename K, typename V>
class HashMap
{
private:
	struct Node
	{
		K key;
		V value;
		Node* next;
		Node(const K& k, const V& v) : key(k), value(v), next(nullptr) {}
	};

	Node** table;
	int capacity;
	int count;

	// Section 7.4: fixed hash function, index = key % capacity.
	int hashFunc(const K& key, int cap) const { return key % cap; }

	// Section 7.4: used to find the smallest prime >= 2 x old capacity.
	bool isPrime(int n) const
	{
		if (n < 2)
			return false;
		for (int i = 2; i * i <= n; i++)
		{
			if (n % i == 0)
				return false;
		}
		return true;
	}

	// Section 7.4: new capacity = smallest prime number >= 2 x old capacity (11 -> 23 -> 47 -> 97 -> 197).
	int nextPrime(int n) const
	{
		while (!isPrime(n))
			n++;
		return n;
	}

	// Section 7.4 / 7.6: O(n). Re-insert every active entry using the new capacity. The table never shrinks.
	void resize()
	{
		int newCap = nextPrime(2 * capacity);
		Node** newTable = new Node * [newCap];
		for (int i = 0; i < newCap; i++)
			newTable[i] = nullptr;
		for (int i = 0; i < capacity; i++)
		{
			Node* cur = table[i];
			while (cur)
			{
				Node* next = cur->next;
				int idx = hashFunc(cur->key, newCap);
				cur->next = newTable[idx];
				newTable[idx] = cur;
				cur = next;
			}
		}
		delete[] table;
		table = newTable;
		capacity = newCap;
	}

public:
	// Section 7.4: initial capacity is 11.
	HashMap()
	{
		capacity = 11;
		count = 0;
		table = new Node * [capacity];
		for (int i = 0; i < capacity; i++)
			table[i] = nullptr;
	}

	// Section 7.7: free every chain node and the table. The Incident objects are NOT deleted here (BST owns them).
	~HashMap()
	{
		for (int i = 0; i < capacity; i++)
		{
			Node* cur = table[i];
			while (cur)
			{
				Node* next = cur->next;
				delete cur;
				cur = next;
			}
		}
		delete[] table;
	}

	// Section 7.4: insert, then resize immediately if load factor (active entries / capacity) > 0.75.
	// Section 7.6: O(1) average. Returns false for a duplicate key.
	bool insert(const K& key, const V& value)
	{
		V temp;
		if (find(key, temp))
			return false;
		int idx = hashFunc(key, capacity);
		Node* n = new Node(key, value);
		n->next = table[idx];
		table[idx] = n;
		count++;
		if (count * 4 > capacity * 3)
			resize();
		return true;
	}

	// Section 5 INC_FIND, duplicate check, REQUEST / INC_CLOSE lookup. Section 7.6: O(1) average.
	bool find(const K& key, V& out) const
	{
		Node* cur = table[hashFunc(key, capacity)];
		while (cur)
		{
			if (cur->key == key)
			{
				out = cur->value;
				return true;
			}
			cur = cur->next;
		}
		return false;
	}

	// Section 4: a closed incident must leave the hash table. Section 7.6: O(1) average.
	bool remove(const K& key)
	{
		int idx = hashFunc(key, capacity);
		Node* cur = table[idx];
		Node* prev = nullptr;
		while (cur && cur->key != key)
		{
			prev = cur;
			cur = cur->next;
		}
		if (!cur)
			return false;
		if (prev)
			prev->next = cur->next;
		else
			table[idx] = cur->next;
		delete cur;
		count--;
		return true;
	}

	// Section 5 HASH_STATS: number of active entries.
	int size() const { return count; }

	// Section 5 HASH_STATS: current capacity.
	int getCapacity() const { return capacity; }
};
