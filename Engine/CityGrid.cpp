#include <sstream>
#include <cctype>
#include "CityGrid.h"

static string trim(const string& s)  // space + tab trim
{
	int b = 0;
	int e = (int)s.size();
	while (b < e && (s[b] == ' ' || s[b] == '\t'))
		b++;
	while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t'))
		e--;
	return s.substr(b, e - b);
}

static void stripCR(string& line)  // trailing carriage remove
{
	if (!line.empty() && line[line.size() - 1] == '\r')
		line.erase(line.size() - 1);
}

static bool parseInt(const string& s, int lo, int hi, int& out)  // integer fields check
{
	if (s.empty() || s.size() > 9)
		return false;
	int v = 0;
	for (int i = 0; i < (int)s.size(); i++)
	{
		if (!isdigit((unsigned char)s[i]))
			return false;
		v = v * 10 + (s[i] - '0');
	}
	if (v < lo || v > hi)
		return false;
	out = v;
	return true;
}

static bool validType(const string& s)   // type check
{
	return s == "HOSPITAL" || s == "FIRE" || s == "POLICE" || s == "DEPOT" || s == "PLAIN";
}

static bool validCategory(const string& s)    // category check
{
	return s == "MEDICAL" || s == "FIRE" || s == "CRIME";
}

static int splitFields(const string& line, string f[], int maxF)  // split fields + check for invalid no of fields
{
	int count = 0;
	string cur = "";
	for (int i = 0; i < (int)line.size(); i++)
	{
		if (line[i] == '|')
		{
			if (count < maxF)
				f[count] = cur;
			count++;
			cur = "";
		}
		else
			cur += line[i];
	}
	if (count < maxF)
		f[count] = cur;
	count++;
	return count;
}

static void printJunction(Junction j)
{
	cout << "JUNCTION " << j.id << " " << j.name << " " << j.type << endl;
}

static void printJunctionId(Junction j)
{
	cout << " " << j.id;
}

static void printIncident(Incident* i)
{
	cout << "INCIDENT " << i->id << " junction=" << i->junctionId << " category=" << i->category
		<< " severity=" << i->severity << " time=" << i->timestamp << " status=" << i->status << endl;
}

static void printIncidentId(Incident* i)
{
	cout << " " << i->id;
}

static string facilityType(const string& category)  // incident category to junction type needed
{
	if (category == "MEDICAL")
		return "HOSPITAL";
	if (category == "FIRE")
		return "FIRE";
	return "POLICE";
}

static string notFound(int id)  // junction not found reason
{
	ostringstream oss;
	oss << "junction " << id << " not found";
	return oss.str();
}

static int* orderBuf = nullptr;  // filled by collectIndex during AVL inorder
static int orderCount = 0;

static void collectIndex(Junction j)
{
	orderBuf[orderCount++] = j.index;
}

static int expectedArgs(const string& cmd)
{
	if (cmd == "CITY_ADD" || cmd == "INC_REPORT")
		return cmd == "CITY_ADD" ? 3 : 5;
	if (cmd == "ROUTE" || cmd == "WITHIN" || cmd == "NEAREST" || cmd == "ROAD_ADD" || cmd == "ROAD_REMOVE")
		return 2;
	if (cmd == "CITY_FIND" || cmd == "INC_FIND" || cmd == "INC_CLOSE" || cmd == "REQUEST" ||
		cmd == "ROAD_LIST" || cmd == "BFS" || cmd == "DFS")
		return 1;
	if (cmd == "CITY_LIST" || cmd == "CITY_PREORDER" || cmd == "INC_LIST" || cmd == "INC_PREORDER" ||
		cmd == "PRIORITY_NEXT" || cmd == "PRIORITY_SERVE" || cmd == "PRIORITY_COUNT" || cmd == "HASH_STATS" ||
		cmd == "GRAPH_STATS" || cmd == "COMPONENTS" || cmd == "CYCLE" || cmd == "DISPATCH_NEXT")
		return 0;
	return -1;
}

CityGrid::CityGrid() : heap(higherPriority) // constructor initializes the heap with the comparison function.
{
	indexCap = 16;
	byIndex = new Junction* [indexCap];
}

CityGrid::~CityGrid() // graph, AVL, BST, hash and heap free themselves
{
	delete [] byIndex;
}

void CityGrid::addJunction(int id, const string& name, const string& type) // AVL insert + new graph vertex + index to junction lookup
{
	int index = graph.addVertex(id);
	if (index == indexCap)
	{
		Junction** bigger = new Junction* [indexCap * 2];
		for (int i = 0; i < indexCap; i++)
			bigger[i] = byIndex[i];
		delete [] byIndex;
		byIndex = bigger;
		indexCap *= 2;
	}
	junctions.add(id, Junction(id, name, type, index));
	byIndex[index] = junctions.find(id);
}

int CityGrid::vertexOf(int id) const // junction ID to vertex index through the AVL (junction must exist)
{
	return junctions.find(id)->index;
}

int* CityGrid::sortedVertices() const // vertex indices in ascending junction ID, AVL inorder O(V)
{
	int* order = new int [junctions.size()];
	orderBuf = order;
	orderCount = 0;
	junctions.printInOrder(collectIndex);
	return order;
}

int* CityGrid::pathTo(int target, const int hops[], const int parent[]) const // route from BFS start to target built from parents
{
	int len = hops[target] + 1;
	int* path = new int [len];
	int v = target;
	for (int i = len - 1; i >= 0; i--)
	{
		path[i] = v;
		v = parent[v];
	}
	return path;
}

int CityGrid::findNearest(const int ascending[], const int hops[], const string& type) const // smallest hops, smallest ID on ties, -1 if none
{
	int best = -1;
	for (int i = 0; i < graph.vertexCount(); i++)
	{
		int v = ascending[i];
		if (hops[v] == -1 || byIndex[v]->type != type)
			continue;
		if (best == -1 || hops[v] < hops[best])
			best = v;
	}
	return best;
}

void CityGrid::printVertices(const int list[], int n) const // prints " id id id" and newline
{
	for (int i = 0; i < n; i++)
		cout << " " << graph.idOf(list[i]);
	cout << endl;
}

void CityGrid::addIncident(int id , int junctionId , const string& category , int severity , int timestamp) // incident creation and insertion into BST(owns) and hash table(has pointer)
{
	Incident* inc = new Incident(id, junctionId, category, severity, timestamp);
	incidents.insert(id, inc);
	hash.insert(id, inc);
}

void CityGrid::error(int lineNo , const string& reason) const // error message print
{
	cout << "ERROR line " << lineNo << ": " << reason << endl;
}

void CityGrid::loadJunctions(istream& in, const string& fileName)  // (Jucntions) count blank lines aswell, check errors and LOAD summary
{
	string line;
	int lineNo = 0;
	int accepted = 0;
	int rejected = 0;
	while (getline(in, line))
	{
		lineNo++;
		stripCR(line);
		if (trim(line).empty())
			continue;
		string f[4];
		int n = splitFields(line, f, 4);
		string reason = "";
		int id = 0;
		if (n != 3)
			reason = "wrong field count";
		else
		{
			f[0] = trim(f[0]);
			f[1] = trim(f[1]);
			f[2] = trim(f[2]);
			if (!parseInt(f[0], 1, 999999999, id))
				reason = "invalid junction ID";
			else if (f[1].empty())
				reason = "empty name";
			else if (!validType(f[2]))
				reason = "invalid type";
			else if (junctions.find(id))
				reason = "duplicate junction ID";
		}
		if (reason != "")
		{
			cout << "ERROR " << fileName << ":" << lineNo << ": " << reason << endl;
			rejected++;
		}
		else
		{
			addJunction(id, f[1], f[2]);
			accepted++;
		}
	}
	cout << "LOAD " << fileName << ": " << accepted << " accepted, " << rejected << " rejected" << endl;
}

void CityGrid::loadIncidents(istream& in , const string& fileName)  // (Incidents) count blank lines aswell, check errors and LOAD summary
{
	string line;
	int lineNo = 0;
	int accepted = 0;
	int rejected = 0;
	while (getline(in, line))
	{
		lineNo++;
		stripCR(line);
		if (trim(line).empty())
			continue;
		string f[6];
		int n = splitFields(line, f, 6);
		string reason = "";
		int id = 0;
		int jid = 0;
		int sev = 0;
		int ts = 0;
		if (n != 5)
			reason = "wrong field count";
		else
		{
			for (int i = 0; i < 5; i++)
				f[i] = trim(f[i]);
			Incident* temp = nullptr;
			if (!parseInt(f[0], 1, 999999999, id))
				reason = "invalid incident ID";
			else if (!parseInt(f[1], 1, 999999999, jid))
				reason = "invalid junction ID";
			else if (!validCategory(f[2]))
				reason = "invalid category";
			else if (!parseInt(f[3], 1, 5, sev))
				reason = "invalid severity";
			else if (!parseInt(f[4], 0, 999999999, ts))
				reason = "invalid timestamp";
			else if (hash.find(id, temp))
				reason = "duplicate incident ID";
			else if (!junctions.find(jid))
			{
				ostringstream oss;
				oss << "junction " << jid << " not found";
				reason = oss.str();
			}
		}
		if (reason != "")
		{
			cout << "ERROR " << fileName << ":" << lineNo << ": " << reason << endl;
			rejected++;
		}
		else
		{
			addIncident(id, jid, f[2], sev, ts);
			accepted++;
		}
	}
	cout << "LOAD " << fileName << ": " << accepted << " accepted, " << rejected << " rejected" << endl;
}

void CityGrid::loadRoads(istream& in, const string& fileName)  // (Roads) count blank lines aswell, check errors and LOAD summary
{
	string line;
	int lineNo = 0;
	int accepted = 0;
	int rejected = 0;
	while (getline(in, line))
	{
		lineNo++;
		stripCR(line);
		if (trim(line).empty())
			continue;
		string f[3];
		int n = splitFields(line, f, 3);
		string reason = "";
		int a = 0;
		int b = 0;
		if (n != 2)
			reason = "wrong field count";
		else
		{
			f[0] = trim(f[0]);
			f[1] = trim(f[1]);
			if (!parseInt(f[0], 1, 999999999, a))
				reason = "invalid junction ID";
			else if (!parseInt(f[1], 1, 999999999, b))
				reason = "invalid junction ID";
			else if (a == b)
				reason = "same junction";
			else if (!junctions.find(a))
				reason = notFound(a);
			else if (!junctions.find(b))
				reason = notFound(b);
			else if (!graph.addRoad(vertexOf(a), vertexOf(b)))
				reason = "duplicate road";
		}
		if (reason != "")
		{
			cout << "ERROR " << fileName << ":" << lineNo << ": " << reason << endl;
			rejected++;
		}
		else
			accepted++;
	}
	cout << "LOAD " << fileName << ": " << accepted << " accepted, " << rejected << " rejected" << endl;
}

void CityGrid::runScript(istream& in)  // run scripts, print output after >
{
	string line;
	int lineNo = 0;
	while (getline(in, line))
	{
		lineNo++;
		stripCR(line);
		string cmd = trim(line);
		if (cmd.empty() || cmd[0] == '#')
			continue;
		cout << "> " << cmd << endl;
		execute(cmd, lineNo);
	}
}

void CityGrid::execute(const string& line , int lineNo)  // execute the commands (called by runscript)
{
	istringstream iss(line);
	string t[8];
	int n = 0;
	string tok;
	while (iss >> tok)
	{
		if (n < 8)
			t[n] = tok;
		n++;
	}
	int expected = expectedArgs(t[0]);
	if (expected == -1)
	{
		error(lineNo, "unknown command " + t[0]);
		return;
	}
	if (n - 1 != expected)
	{
		error(lineNo, "wrong argument count");
		return;
	}
	if (t[0] == "CITY_ADD")
		cityAdd(t, lineNo);
	else if (t[0] == "CITY_FIND")
		cityFind(t, lineNo);
	else if (t[0] == "CITY_LIST")
	{
		cout << "JUNCTIONS " << junctions.size() << endl;
		junctions.printInOrder(printJunction);
	}
	else if (t[0] == "CITY_PREORDER")
	{
		cout << "JUNCTION PREORDER";
		if (junctions.size() == 0)
			cout << " EMPTY";
		else
			junctions.printPreOrder(printJunctionId);
		cout << endl;
	}
	else if (t[0] == "INC_REPORT")
		incReport(t, lineNo);
	else if (t[0] == "INC_FIND")
		incFind(t, lineNo);
	else if (t[0] == "INC_LIST")
	{
		cout << "INCIDENTS " << incidents.size() << endl;
		incidents.inorder(printIncident);
	}
	else if (t[0] == "INC_PREORDER")
	{
		cout << "INCIDENT PREORDER";
		if (incidents.size() == 0)
			cout << " EMPTY";
		else
			incidents.preorder(printIncidentId);
		cout << endl;
	}
	else if (t[0] == "INC_CLOSE")
		incClose(t, lineNo);
	else if (t[0] == "REQUEST")
		request(t, lineNo);
	else if (t[0] == "PRIORITY_NEXT")
		priorityNext();
	else if (t[0] == "PRIORITY_SERVE")
		priorityServe();
	else if (t[0] == "PRIORITY_COUNT")
		cout << "PENDING " << heap.size() << endl;
	else if (t[0] == "HASH_STATS")
		cout << "HASH capacity=" << hash.getCapacity() << " size=" << hash.size() << endl;
	else if (t[0] == "ROAD_ADD")
		roadAdd(t, lineNo);
	else if (t[0] == "ROAD_REMOVE")
		roadRemove(t, lineNo);
	else if (t[0] == "ROAD_LIST")
		roadList(t, lineNo);
	else if (t[0] == "GRAPH_STATS")
		cout << "GRAPH vertices=" << graph.vertexCount() << " roads=" << graph.roadCount() << endl;
	else if (t[0] == "BFS")
		bfs(t, lineNo);
	else if (t[0] == "DFS")
		dfs(t, lineNo);
	else if (t[0] == "ROUTE")
		route(t, lineNo);
	else if (t[0] == "WITHIN")
		within(t, lineNo);
	else if (t[0] == "COMPONENTS")
		components();
	else if (t[0] == "CYCLE")
		cout << (graph.hasCycle() ? "CYCLE YES" : "CYCLE NO") << endl;
	else if (t[0] == "NEAREST")
		nearest(t, lineNo);
	else if (t[0] == "DISPATCH_NEXT")
		dispatchNext();
}

void CityGrid::cityAdd(string t[], int lineNo) // Junction add with checks
{
	int id = 0;
	if (!parseInt(t[1], 1, 999999999, id))
		error(lineNo, "invalid junction ID");
	else if (t[2].find('|') != string::npos)
		error(lineNo, "invalid name");
	else if (!validType(t[3]))
		error(lineNo, "invalid type");
	else if (junctions.find(id))
		error(lineNo, "duplicate junction ID");
	else
	{
		addJunction(id, t[2], t[3]);
		cout << "JUNCTION ADDED " << id << endl;
	}
}

void CityGrid::cityFind(string t [] , int lineNo)  // Junction find with checks
{
	int id = 0;
	if (!parseInt(t[1], 1, 999999999, id))
	{
		error(lineNo, "invalid junction ID");
		return;
	}
	Junction* j = junctions.find(id);
	if (!j)
	{
		ostringstream oss;
		oss << "junction " << id << " not found";
		error(lineNo, oss.str());
		return;
	}
	printJunction(*j);
}

void CityGrid::incReport(string t [] , int lineNo) // Incident report with checks
{
	int id = 0;
	int jid = 0;
	int sev = 0;
	int ts = 0;
	Incident* temp = nullptr;
	if (!parseInt(t[1], 1, 999999999, id))
		error(lineNo, "invalid incident ID");
	else if (!parseInt(t[2], 1, 999999999, jid))
		error(lineNo, "invalid junction ID");
	else if (!validCategory(t[3]))
		error(lineNo, "invalid category");
	else if (!parseInt(t[4], 1, 5, sev))
		error(lineNo, "invalid severity");
	else if (!parseInt(t[5], 0, 999999999, ts))
		error(lineNo, "invalid timestamp");
	else if (hash.find(id, temp))
		error(lineNo, "duplicate incident ID");
	else if (!junctions.find(jid))
	{
		ostringstream oss;
		oss << "junction " << jid << " not found";
		error(lineNo, oss.str());
	}
	else
	{
		addIncident(id, jid, t[3], sev, ts);
		cout << "INCIDENT REPORTED " << id << endl;
	}
}

void CityGrid::incFind(string t [] , int lineNo) // Incident find with checks
{
	int id = 0;
	Incident* inc = nullptr;
	if (!parseInt(t[1], 1, 999999999, id))
	{
		error(lineNo, "invalid incident ID");
		return;
	}
	if (!hash.find(id, inc))
	{
		ostringstream oss;
		oss << "incident " << id << " not found";
		error(lineNo, oss.str());
		return;
	}
	printIncident(inc);
}

void CityGrid::incClose(string t[], int lineNo) // (pending) remove heap, hash then bst 
{
	int id = 0;
	Incident* inc = nullptr;
	if (!parseInt(t[1], 1, 999999999, id))
	{
		error(lineNo, "invalid incident ID");
		return;
	}
	if (!hash.find(id, inc))
	{
		ostringstream oss;
		oss << "incident " << id << " not found";
		error(lineNo, oss.str());
		return;
	}
	if (inc->status == "PENDING")
		heap.removeById(id);
	hash.remove(id);
	incidents.remove(id);
	cout << "INCIDENT CLOSED " << id << endl;
}

void CityGrid::request(string t[], int lineNo) // changes from rep to pend + checks
{
	int id = 0;
	Incident* inc = nullptr;
	if (!parseInt(t[1], 1, 999999999, id))
	{
		error(lineNo, "invalid incident ID");
		return;
	}
	if (!hash.find(id, inc))
	{
		ostringstream oss;
		oss << "incident " << id << " not found";
		error(lineNo, oss.str());
		return;
	}
	if (inc->status == "PENDING")
	{
		ostringstream oss;
		oss << "incident " << id << " is already PENDING";
		error(lineNo, oss.str());
		return;
	}
	inc->status = "PENDING";
	heap.insert(inc);
	cout << "INCIDENT PENDING " << id << endl;
}

void CityGrid::priorityNext() // peek max from the heap
{
	Incident* inc = nullptr;
	if (!heap.peek(inc))
		cout << "NO PENDING INCIDENTS" << endl;
	else
		printIncident(inc);
}

void CityGrid::priorityServe()  // serve the highest priority incident, remove it from the heap, hash and BST, and print the message
{
	Incident* inc = nullptr;
	if (!heap.extractMax(inc))
	{
		cout << "NO PENDING INCIDENTS" << endl;
		return;
	}
	int id = inc->id;
	hash.remove(id);
	incidents.remove(id);
	cout << "INCIDENT SERVED " << id << endl;
}

void CityGrid::roadAdd(string t[], int lineNo) // Road add with checks
{
	int a = 0;
	int b = 0;
	if (!parseInt(t[1], 1, 999999999, a))
		error(lineNo, "invalid junction ID");
	else if (!parseInt(t[2], 1, 999999999, b))
		error(lineNo, "invalid junction ID");
	else if (a == b)
		error(lineNo, "same junction");
	else if (!junctions.find(a))
		error(lineNo, notFound(a));
	else if (!junctions.find(b))
		error(lineNo, notFound(b));
	else if (!graph.addRoad(vertexOf(a), vertexOf(b)))
		error(lineNo, "duplicate road");
	else
		cout << "ROAD ADDED " << a << " " << b << endl;
}

void CityGrid::roadRemove(string t[], int lineNo) // Road remove with checks (either direction)
{
	int a = 0;
	int b = 0;
	if (!parseInt(t[1], 1, 999999999, a))
		error(lineNo, "invalid junction ID");
	else if (!parseInt(t[2], 1, 999999999, b))
		error(lineNo, "invalid junction ID");
	else if (a == b)
		error(lineNo, "same junction");
	else if (!junctions.find(a))
		error(lineNo, notFound(a));
	else if (!junctions.find(b))
		error(lineNo, notFound(b));
	else if (!graph.removeRoad(vertexOf(a), vertexOf(b)))
	{
		ostringstream oss;
		oss << "road " << a << " " << b << " not found";
		error(lineNo, oss.str());
	}
	else
		cout << "ROAD REMOVED " << a << " " << b << endl;
}

void CityGrid::roadList(string t[], int lineNo) // neighbours of one junction in ascending ID
{
	int id = 0;
	if (!parseInt(t[1], 1, 999999999, id))
		error(lineNo, "invalid junction ID");
	else if (!junctions.find(id))
		error(lineNo, notFound(id));
	else
	{
		int v = vertexOf(id);
		int d = graph.degree(v);
		int* list = new int [d];
		graph.neighbours(v, list);
		cout << "ROADS " << id << ":";
		if (d == 0)
			cout << " NONE" << endl;
		else
			printVertices(list, d);
		delete [] list;
	}
}

void CityGrid::bfs(string t[], int lineNo) // BFS visit order from one junction
{
	int id = 0;
	if (!parseInt(t[1], 1, 999999999, id))
		error(lineNo, "invalid junction ID");
	else if (!junctions.find(id))
		error(lineNo, notFound(id));
	else
	{
		int V = graph.vertexCount();
		int* hops = new int [V];
		int* parent = new int [V];
		int* order = new int [V];
		int n = graph.bfs(vertexOf(id), hops, parent, order);
		cout << "BFS " << id << ":";
		printVertices(order, n);
		delete [] hops;
		delete [] parent;
		delete [] order;
	}
}

void CityGrid::dfs(string t[], int lineNo) // DFS visit order from one junction
{
	int id = 0;
	if (!parseInt(t[1], 1, 999999999, id))
		error(lineNo, "invalid junction ID");
	else if (!junctions.find(id))
		error(lineNo, notFound(id));
	else
	{
		int* order = new int [graph.vertexCount()];
		int n = graph.dfs(vertexOf(id), order);
		cout << "DFS " << id << ":";
		printVertices(order, n);
		delete [] order;
	}
}

void CityGrid::route(string t[], int lineNo) // fewest roads route from BFS parents
{
	int a = 0;
	int b = 0;
	if (!parseInt(t[1], 1, 999999999, a))
		error(lineNo, "invalid junction ID");
	else if (!parseInt(t[2], 1, 999999999, b))
		error(lineNo, "invalid junction ID");
	else if (!junctions.find(a))
		error(lineNo, notFound(a));
	else if (!junctions.find(b))
		error(lineNo, notFound(b));
	else
	{
		int V = graph.vertexCount();
		int* hops = new int [V];
		int* parent = new int [V];
		int* order = new int [V];
		graph.bfs(vertexOf(a), hops, parent, order);
		int target = vertexOf(b);
		if (hops[target] == -1)
			cout << "ROUTE " << a << " " << b << ": UNREACHABLE" << endl;
		else
		{
			int* path = pathTo(target, hops, parent);
			cout << "ROUTE " << a << " " << b << " hops=" << hops[target] << ":";
			printVertices(path, hops[target] + 1);
			delete [] path;
		}
		delete [] hops;
		delete [] parent;
		delete [] order;
	}
}

void CityGrid::within(string t[], int lineNo) // junctions 1..k roads away, ascending ID
{
	int id = 0;
	int k = 0;
	if (!parseInt(t[1], 1, 999999999, id))
		error(lineNo, "invalid junction ID");
	else if (!parseInt(t[2], 0, 999999999, k))
		error(lineNo, "invalid hop count");
	else if (!junctions.find(id))
		error(lineNo, notFound(id));
	else
	{
		int V = graph.vertexCount();
		int* hops = new int [V];
		int* parent = new int [V];
		int* order = new int [V];
		graph.bfs(vertexOf(id), hops, parent, order);
		int* ascending = sortedVertices();
		int* result = new int [V];
		int n = 0;
		for (int i = 0; i < V; i++)
		{
			int v = ascending[i];
			if (hops[v] >= 1 && hops[v] <= k)
				result[n++] = v;
		}
		cout << "WITHIN " << id << " " << k << ":";
		if (n == 0)
			cout << " NONE" << endl;
		else
			printVertices(result, n);
		delete [] hops;
		delete [] parent;
		delete [] order;
		delete [] ascending;
		delete [] result;
	}
}

void CityGrid::nearest(string t[], int lineNo) // nearest junction of a type, changes nothing
{
	int id = 0;
	if (!parseInt(t[1], 1, 999999999, id))
		error(lineNo, "invalid junction ID");
	else if (!validType(t[2]))
		error(lineNo, "invalid type");
	else if (!junctions.find(id))
		error(lineNo, notFound(id));
	else
	{
		int V = graph.vertexCount();
		int* hops = new int [V];
		int* parent = new int [V];
		int* order = new int [V];
		graph.bfs(vertexOf(id), hops, parent, order);
		int* ascending = sortedVertices();
		int best = findNearest(ascending, hops, t[2]);
		cout << "NEAREST " << id << " " << t[2] << ":";
		if (best == -1)
			cout << " NONE" << endl;
		else
			cout << " " << graph.idOf(best) << " hops=" << hops[best] << endl;
		delete [] hops;
		delete [] parent;
		delete [] order;
		delete [] ascending;
	}
}

void CityGrid::components() // connected components, ordered by smallest ID
{
	int V = graph.vertexCount();
	int* ascending = sortedVertices();
	int* members = new int [V];
	int* start = new int [V + 1];
	int total = graph.components(ascending, members, start);
	cout << "COMPONENTS " << total << endl;
	for (int c = 0; c < total; c++)
	{
		cout << "COMPONENT";
		printVertices(members + start[c], start[c + 1] - start[c]);
	}
	delete [] ascending;
	delete [] members;
	delete [] start;
}

void CityGrid::dispatchNext() // top pending incident goes to the nearest facility of the needed type
{
	Incident* inc = nullptr;
	if (!heap.peek(inc))
	{
		cout << "NO PENDING INCIDENTS" << endl;
		return;
	}
	string type = facilityType(inc->category);
	int V = graph.vertexCount();
	int* hops = new int [V];
	int* parent = new int [V];
	int* order = new int [V];
	graph.bfs(vertexOf(inc->junctionId), hops, parent, order);
	int* ascending = sortedVertices();
	int best = findNearest(ascending, hops, type);
	if (best == -1)
		cout << "NO UNIT " << inc->id << " " << type << endl;
	else
	{
		int id = inc->id;
		int* path = pathTo(best, hops, parent);
		cout << "DISPATCHED " << id << " unit=" << graph.idOf(best) << " hops=" << hops[best] << " route:";
		printVertices(path, hops[best] + 1);
		delete [] path;
		heap.extractMax(inc);
		hash.remove(id);
		incidents.remove(id);
	}
	delete [] hops;
	delete [] parent;
	delete [] order;
	delete [] ascending;
}
