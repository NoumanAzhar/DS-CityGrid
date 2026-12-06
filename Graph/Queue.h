#pragma once

template <typename T>

class Queue
{
private:
	struct Node
	{
		T data;
		Node* next;

		Node(const T& d)
		{
			data = d;
			next = nullptr;
		}
	};

	Node* front;
	Node* back;
	int count;

public:
	Queue()
	{
		front = nullptr;
		back = nullptr;
		count = 0;
	}

	~Queue()
	{
		while ( front != nullptr )
		{
			Node* n = front;
			front = front->next;
			delete n;
		}
	}

	int size() const
	{
		return count;
	}

	bool isEmpty() const
	{
		return count == 0;
	}

	void enqueue(const T& value)
	{
		Node* n = new Node(value);
		if ( back == nullptr )
			front = n;
		else
			back->next = n;
		back = n;
		count++;
	}

	bool dequeue(T& out)
	{
		if ( front == nullptr )
			return false;
		Node* n = front;
		out = n->data;
		front = front->next;
		if ( front == nullptr )
			back = nullptr;
		delete n;
		count--;
		return true;
	}
};
