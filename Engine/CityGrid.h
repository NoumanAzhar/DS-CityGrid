#pragma once
#include <iostream>
#include <string>
#include "Junction.h"
#include "Incident.h"
#include "AVL.h"
#include "BST.h"
#include "HashMap.h"
#include "MaxHeap.h"
#include "Graph.h"
using namespace std;

class CityGrid
{
private:
	AVL<int, Junction> junctions;
	BST<int, Incident*> incidents;
	HashMap<int, Incident*> hash;
	MaxHeap<Incident*> heap;
	Graph graph;
	Junction** byIndex;
	int indexCap;

	void addIncident(int id, int junctionId, const string& category, int severity, int timestamp);
	void addJunction(int id, const string& name, const string& type);
	int vertexOf(int id) const;
	int* sortedVertices() const;
	int* pathTo(int target, const int hops[], const int parent[]) const;
	int findNearest(const int ascending[], const int hops[], const string& type) const;
	void printVertices(const int list[], int n) const;
	void error(int lineNo, const string& reason) const;
	void execute(const string& line, int lineNo);

	void cityAdd(string t[], int lineNo);
	void cityFind(string t[], int lineNo);
	void incReport(string t[], int lineNo);
	void incFind(string t[], int lineNo);
	void incClose(string t[], int lineNo);
	void request(string t[], int lineNo);
	void priorityNext();
	void priorityServe();

	void roadAdd(string t[], int lineNo);
	void roadRemove(string t[], int lineNo);
	void roadList(string t[], int lineNo);
	void bfs(string t[], int lineNo);
	void dfs(string t[], int lineNo);
	void route(string t[], int lineNo);
	void within(string t[], int lineNo);
	void nearest(string t[], int lineNo);
	void components();
	void dispatchNext();

public:
	CityGrid();
	~CityGrid();

	void loadJunctions(istream& in, const string& fileName);
	void loadIncidents(istream& in, const string& fileName);
	void loadRoads(istream& in, const string& fileName);
	void runScript(istream& in);
};
