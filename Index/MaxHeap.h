#pragma once

template <typename T>

class MaxHeap
{
private:
	T* arr;
	int currSize;
	int capacity;
	bool ( *higher )( T , T );

	int parent(int i) const
	{
		return ( i - 1 ) / 2;
	}
	int left(int i) const
	{
		return 2 * i + 1;
	}
	int right(int i) const
	{
		return 2 * i + 2;
	}

	void grow()
	{
		T* bigger = new T [capacity * 2];
		for ( int i = 0; i < currSize; i++ )
			bigger [i] = arr [i];
		delete [] arr;
		arr = bigger;
		capacity *= 2;
	}

	void heapifyUp(int idx)
	{
		while ( idx > 0 && higher(arr [idx] , arr [parent(idx)]) )
		{
			T t = arr [idx];
			arr [idx] = arr [parent(idx)];
			arr [parent(idx)] = t;
			idx = parent(idx);
		}
	}

	void heapifyDown(int idx)
	{
		while ( true )
		{
			int s = idx;
			int l = left(idx);
			int r = right(idx);
			if ( l < currSize && higher(arr [l] , arr [s]) )
				s = l;
			if ( r < currSize && higher(arr [r] , arr [s]) )
				s = r;
			if ( s == idx )
				break;
			T t = arr [idx];
			arr [idx] = arr [s];
			arr [s] = t;
			idx = s;
		}
	}

public:
	MaxHeap(bool ( *cmp )( T , T ))
	{
		higher = cmp;
		capacity = 16;
		currSize = 0;
		arr = new T [capacity];
	}

	~MaxHeap() 
	{
	delete [] arr;
	}

	int size() const 
	{
	return currSize;
	}

	void insert(const T& value)
	{
		if ( currSize == capacity )
			grow();
		arr [currSize] = value;
		currSize++;
		heapifyUp(currSize - 1);
	}

	bool peek(T& out) const
	{
		if ( currSize == 0 )
			return false;
		out = arr [0];
		return true;
	}

	bool extractMax(T& out)
	{
		if ( currSize == 0 )
			return false;
		out = arr [0];
		currSize--;
		if ( currSize > 0 )
		{
			arr [0] = arr [currSize];
			heapifyDown(0);
		}
		return true;
	}

	bool removeById(int id)
	{
		int i = 0;
		while ( i < currSize && arr [i]->id != id )
			i++;
		if ( i == currSize )
			return false;
		currSize--;
		if ( i == currSize )
			return true;
		arr [i] = arr [currSize];
		if ( i > 0 && higher(arr [i] , arr [parent(i)]) )
			heapifyUp(i);
		else
			heapifyDown(i);
		return true;
	}
};
