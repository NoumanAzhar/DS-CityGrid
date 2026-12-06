#pragma once
#include "Queue.h"
#include "Stack.h"

class Graph
{
private:
	struct Edge
	{
		int to;
		Edge* next;

		Edge(int t , Edge* n)
		{
			to = t;
			next = n;
		}
	};

	struct Frame
	{
		int vertex;
		int parent;
		Edge* next;
	};

	Edge** adj;
	int* vertexId;
	int count;
	int capacity;
	int roads;

	void grow()
	{
		Edge** biggerAdj = new Edge* [capacity * 2];
		int* biggerId = new int [capacity * 2];
		for ( int i = 0; i < count; i++ )
		{
			biggerAdj [i] = adj [i];
			biggerId [i] = vertexId [i];
		}
		delete [] adj;
		delete [] vertexId;
		adj = biggerAdj;
		vertexId = biggerId;
		capacity *= 2;
	}

	void insertEdge(int from , int to)
	{
		Edge** cur = &adj [from];
		while ( *cur != nullptr && vertexId [( *cur )->to] < vertexId [to] )
			cur = &( *cur )->next;
		*cur = new Edge(to , *cur);
	}

	bool removeEdge(int from , int to)
	{
		Edge** cur = &adj [from];
		while ( *cur != nullptr && ( *cur )->to != to )
			cur = &( *cur )->next;
		if ( *cur == nullptr )
			return false;
		Edge* dead = *cur;
		*cur = dead->next;
		delete dead;
		return true;
	}

	void dfsFrom(int start , bool visited [] , int order [] , int& n , bool& cycle) const
	{
		Stack<Frame> st;
		Frame f;
		f.vertex = start;
		f.parent = -1;
		f.next = adj [start];
		visited [start] = true;
		order [n++] = start;
		st.push(f);
		while ( st.pop(f) )
		{
			Edge* e = f.next;
			while ( e != nullptr && visited [e->to] )
			{
				if ( e->to != f.parent )
					cycle = true;
				e = e->next;
			}
			if ( e == nullptr )
				continue;
			f.next = e->next;
			st.push(f);
			Frame child;
			child.vertex = e->to;
			child.parent = f.vertex;
			child.next = adj [e->to];
			visited [e->to] = true;
			order [n++] = e->to;
			st.push(child);
		}
	}

public:
	Graph()
	{
		capacity = 16;
		count = 0;
		roads = 0;
		adj = new Edge* [capacity];
		vertexId = new int [capacity];
	}

	~Graph()
	{
		for ( int i = 0; i < count; i++ )
		{
			while ( adj [i] != nullptr )
			{
				Edge* dead = adj [i];
				adj [i] = dead->next;
				delete dead;
			}
		}
		delete [] adj;
		delete [] vertexId;
	}

	int vertexCount() const
	{
		return count;
	}

	int roadCount() const
	{
		return roads;
	}

	int idOf(int v) const
	{
		return vertexId [v];
	}

	int addVertex(int junctionId)
	{
		if ( count == capacity )
			grow();
		adj [count] = nullptr;
		vertexId [count] = junctionId;
		count++;
		return count - 1;
	}

	bool hasRoad(int a , int b) const
	{
		for ( Edge* e = adj [a]; e != nullptr; e = e->next )
		{
			if ( e->to == b )
				return true;
		}
		return false;
	}

	bool addRoad(int a , int b)
	{
		if ( a == b || hasRoad(a , b) )
			return false;
		insertEdge(a , b);
		insertEdge(b , a);
		roads++;
		return true;
	}

	bool removeRoad(int a , int b)
	{
		if ( !removeEdge(a , b) )
			return false;
		removeEdge(b , a);
		roads--;
		return true;
	}

	int degree(int v) const
	{
		int d = 0;
		for ( Edge* e = adj [v]; e != nullptr; e = e->next )
			d++;
		return d;
	}

	int neighbours(int v , int out []) const
	{
		int n = 0;
		for ( Edge* e = adj [v]; e != nullptr; e = e->next )
			out [n++] = e->to;
		return n;
	}

	int bfs(int start , int hops [] , int parent [] , int order []) const
	{
		for ( int i = 0; i < count; i++ )
		{
			hops [i] = -1;
			parent [i] = -1;
		}
		Queue<int> q;
		int n = 0;
		int u = 0;
		hops [start] = 0;
		q.enqueue(start);
		while ( q.dequeue(u) )
		{
			order [n++] = u;
			for ( Edge* e = adj [u]; e != nullptr; e = e->next )
			{
				if ( hops [e->to] == -1 )
				{
					hops [e->to] = hops [u] + 1;
					parent [e->to] = u;
					q.enqueue(e->to);
				}
			}
		}
		return n;
	}

	int dfs(int start , int order []) const
	{
		bool* visited = new bool [count];
		for ( int i = 0; i < count; i++ )
			visited [i] = false;
		int n = 0;
		bool cycle = false;
		dfsFrom(start , visited , order , n , cycle);
		delete [] visited;
		return n;
	}

	int components(const int ascending [] , int members [] , int start []) const
	{
		bool* visited = new bool [count];
		int* comp = new int [count];
		int* order = new int [count];
		for ( int i = 0; i < count; i++ )
			visited [i] = false;
		int n = 0;
		int total = 0;
		bool cycle = false;
		for ( int i = 0; i < count; i++ )
		{
			int s = ascending [i];
			if ( visited [s] )
				continue;
			int before = n;
			dfsFrom(s , visited , order , n , cycle);
			for ( int k = before; k < n; k++ )
				comp [order [k]] = total;
			total++;
		}
		int* fill = new int [total + 1];
		for ( int c = 0; c <= total; c++ )
			start [c] = 0;
		for ( int v = 0; v < count; v++ )
			start [comp [v] + 1]++;
		for ( int c = 0; c < total; c++ )
			start [c + 1] += start [c];
		for ( int c = 0; c < total; c++ )
			fill [c] = start [c];
		for ( int i = 0; i < count; i++ )
		{
			int v = ascending [i];
			members [fill [comp [v]]++] = v;
		}
		delete [] fill;
		delete [] order;
		delete [] comp;
		delete [] visited;
		return total;
	}

	bool hasCycle() const
	{
		bool* visited = new bool [count];
		int* order = new int [count];
		for ( int i = 0; i < count; i++ )
			visited [i] = false;
		int n = 0;
		bool cycle = false;
		for ( int i = 0; i < count && !cycle; i++ )
		{
			if ( !visited [i] )
				dfsFrom(i , visited , order , n , cycle);
		}
		delete [] order;
		delete [] visited;
		return cycle;
	}
};
