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

static int expectedArgs(const string& cmd)
{
	if (cmd == "CITY_ADD" || cmd == "INC_REPORT")
		return cmd == "CITY_ADD" ? 3 : 5;
	if (cmd == "CITY_FIND" || cmd == "INC_FIND" || cmd == "INC_CLOSE" || cmd == "REQUEST")
		return 1;
	if (cmd == "CITY_LIST" || cmd == "CITY_PREORDER" || cmd == "INC_LIST" || cmd == "INC_PREORDER" ||
		cmd == "PRIORITY_NEXT" || cmd == "PRIORITY_SERVE" || cmd == "PRIORITY_COUNT" || cmd == "HASH_STATS")
		return 0;
	return -1;
}

CityGrid::CityGrid() : heap(higherPriority) {} // constructor initializes the heap with the comparison function.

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
			junctions.add(id, Junction(id, f[1], f[2]));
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
		junctions.add(id, Junction(id, t[2], t[3]));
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