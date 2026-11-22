#pragma once

// Section 7.5: MaxHeap<T> is the emergency priority desk. T is Incident*.
// Array-based, 0-indexed: parent of i is (i - 1) / 2, children are 2i + 1 and 2i + 2.
// The heap never copies or deletes the Incident objects. Section 7.7: no printing.
template <typename T>
class MaxHeap
{
private:
	T* arr;
	int currSize;
	int capacity;
	bool (*higher)(T, T);

	int parent(int i) const { return (i - 1) / 2; }
	int left(int i) const { return 2 * i + 1; }
	int right(int i) const { return 2 * i + 2; }

	// Section 7.5: the array starts with capacity 16 and doubles when full.
	void grow()
	{
		T* bigger = new T[capacity * 2];
		for (int i = 0; i < currSize; i++)
			bigger[i] = arr[i];
		delete[] arr;
		arr = bigger;
		capacity *= 2;
	}

	// Section 7.5: sift-up after insert, using the priority comparator.
	void heapifyUp(int idx)
	{
		while (idx > 0 && higher(arr[idx], arr[parent(idx)]))
		{
			T t = arr[idx];
			arr[idx] = arr[parent(idx)];
			arr[parent(idx)] = t;
			idx = parent(idx);
		}
	}

	// Section 7.5: sift-down after extract-max or remove-by-ID.
	void heapifyDown(int idx)
	{
		while (true)
		{
			int s = idx;
			int l = left(idx);
			int r = right(idx);
			if (l < currSize && higher(arr[l], arr[s]))
				s = l;
			if (r < currSize && higher(arr[r], arr[s]))
				s = r;
			if (s == idx)
				break;
			T t = arr[idx];
			arr[idx] = arr[s];
			arr[s] = t;
			idx = s;
		}
	}

public:
	// Section 7.5: initial capacity 16. The comparator is given by the engine (higherPriority from core/).
	MaxHeap(bool (*cmp)(T, T))
	{
		higher = cmp;
		capacity = 16;
		currSize = 0;
		arr = new T[capacity];
	}

	// Section 7.7: free the array only (the Incident objects belong to the BST).
	~MaxHeap() { delete[] arr; }

	// Section 5 PRIORITY_COUNT / Section 7.6: O(1).
	int size() const { return currSize; }

	// Section 5 REQUEST / Section 7.6: O(log n). Insert at the end, then sift-up.
	void insert(const T& value)
	{
		if (currSize == capacity)
			grow();
		arr[currSize] = value;
		currSize++;
		heapifyUp(currSize - 1);
	}

	// Section 5 PRIORITY_NEXT / Section 7.6: O(1). Shows the top without removing it.
	bool peek(T& out) const
	{
		if (currSize == 0)
			return false;
		out = arr[0];
		return true;
	}

	// Section 5 PRIORITY_SERVE / Section 7.5: O(log n). Move last element to the root, then sift-down.
	bool extractMax(T& out)
	{
		if (currSize == 0)
			return false;
		out = arr[0];
		currSize--;
		if (currSize > 0)
		{
			arr[0] = arr[currSize];
			heapifyDown(0);
		}
		return true;
	}

	// Section 5 INC_CLOSE on a PENDING incident / Section 7.5: find by linear search (O(n)), replace with
	// the last element, shrink the size by one, then sift-up or sift-down to restore the heap.
	bool removeById(int id)
	{
		int i = 0;
		while (i < currSize && arr[i]->id != id)
			i++;
		if (i == currSize)
			return false;
		currSize--;
		if (i == currSize)
			return true;
		arr[i] = arr[currSize];
		if (i > 0 && higher(arr[i], arr[parent(i)]))
			heapifyUp(i);
		else
			heapifyDown(i);
		return true;
	}
};
