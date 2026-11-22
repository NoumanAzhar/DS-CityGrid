#pragma once
#include <iostream>
#include <string>
#include "Junction.h"
#include "Incident.h"
#include "AVL.h"
#include "BST.h"
#include "HashMap.h"
#include "MaxHeap.h"
using namespace std;

// Section 8 / 7.7: CityGrid does all parsing, validation and printing, and keeps the four
// structures synchronized (AVL: junctions, BST: owns incidents, hash table + heap: same Incident*).
class CityGrid
{
private:
	AVL<int, Junction> junctions;
	BST<int, Incident*> incidents;
	HashMap<int, Incident*> hash;
	MaxHeap<Incident*> heap;

	void addIncident(int id, int junctionId, const string& category, int severity, int timestamp);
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

public:
	CityGrid();

	void loadJunctions(istream& in, const string& fileName);
	void loadIncidents(istream& in, const string& fileName);
	void runScript(istream& in);
};
