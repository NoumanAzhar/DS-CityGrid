#pragma once

template <typename T>

class Stack
{
private:
	struct Node
	{
		T data;
		Node* next;

		Node(const T& d , Node* n)
		{
			data = d;
			next = n;
		}
	};

	Node* topNode;
	int count;

public:
	Stack()
	{
		topNode = nullptr;
		count = 0;
	}

	~Stack()
	{
		while ( topNode != nullptr )
		{
			Node* n = topNode;
			topNode = topNode->next;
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

	void push(const T& value)
	{
		topNode = new Node(value , topNode);
		count++;
	}

	bool pop(T& out)
	{
		if ( topNode == nullptr )
			return false;
		Node* n = topNode;
		out = n->data;
		topNode = topNode->next;
		delete n;
		count--;
		return true;
	}
};
