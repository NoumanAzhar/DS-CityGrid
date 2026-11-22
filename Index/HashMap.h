#pragma once

template <typename K, typename V>
class HashMap
{
private:


	struct Node
	{
		K key;
		V value;
		Node* next;
		Node(const K& k, const V& v)
		{
			key = k;
			value = v;
			next = nullptr;
		}
	};

	Node** table;
	int capacity;
	int count;

	int hashFunc(const K& key, int cap) const 
	{
		return key % cap;
	}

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

	int nextPrime(int n) const
	{
		while (!isPrime(n))
			n++;
		return n;
	}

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

	HashMap()
	{
		capacity = 11;
		count = 0;
		table = new Node * [capacity];
		for (int i = 0; i < capacity; i++)
			table[i] = nullptr;
	}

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

	int size() const 
	{
		return count; 
	}

	int getCapacity() const 
	{
		return capacity;
	}
};
