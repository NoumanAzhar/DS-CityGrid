#include <sstream>
#include <cctype>
#include "CityGrid.h"

// Section 3.2: spaces and tabs are trimmed from the ends of fields and script lines.
static string trim(const string& s)
{
	int b = 0;
	int e = (int)s.size();
	while (b < e && (s[b] == ' ' || s[b] == '\t'))
		b++;
	while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t'))
		e--;
	return s.substr(b, e - b);
}

// Section 3.2: a trailing carriage return (Windows files) is removed before anything else.
static void stripCR(string& line)
{
	if (!line.empty() && line[line.size() - 1] == '\r')
		line.erase(line.size() - 1);
}

// Section 3.2: an integer field is valid only if it is 1 to 9 decimal digits (no signs, no other characters).
// The value must also lie in [lo, hi] (Section 3.3 / 3.4).
static bool parseInt(const string& s, int lo, int hi, int& out)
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

// Section 3.3: type is exactly one of HOSPITAL, FIRE, POLICE, DEPOT, PLAIN (case-sensitive).
static bool validType(const string& s)
{
	return s == "HOSPITAL" || s == "FIRE" || s == "POLICE" || s == "DEPOT" || s == "PLAIN";
}

// Section 3.4: category is exactly one of MEDICAL, FIRE, CRIME (case-sensitive).
static bool validCategory(const string& s)
{
	return s == "MEDICAL" || s == "FIRE" || s == "CRIME";
}

// Section 3.3 / 3.4: split a data line on '|'. Returns the real field count; only the first maxF fields are stored.
static int splitFields(const string& line, string f[], int maxF)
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

// Section 5: standard output line "JUNCTION <id> <name> <type>". Used as a visitor for CITY_LIST.
static void printJunction(Junction j)
{
	cout << "JUNCTION " << j.id << " " << j.name << " " << j.type << endl;
}

// Section 5: CITY_PREORDER prints only IDs after "JUNCTION PREORDER".
static void printJunctionId(Junction j)
{
	cout << " " << j.id;
}

// Section 5: standard output line "INCIDENT <id> junction=.. category=.. severity=.. time=.. status=..".
static void printIncident(Incident* i)
{
	cout << "INCIDENT " << i->id << " junction=" << i->junctionId << " category=" << i->category
		<< " severity=" << i->severity << " time=" << i->timestamp << " status=" << i->status << endl;
}

// Section 5: INC_PREORDER prints only IDs after "INCIDENT PREORDER".
static void printIncidentId(Incident* i)
{
	cout << " " << i->id;
}

// Section 5 / 6: number of arguments each command takes, or -1 for an unknown command.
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

// Section 7.5: the heap needs the priority comparator from core/.
CityGrid::CityGrid() : heap(higherPriority) {}

// Section 4 / 5 INC_REPORT: one Incident object allocated with new, owned by the BST,
// the hash table stores the same pointer. Status starts as REPORTED.
void CityGrid::addIncident(int id, int junctionId, const string& category, int severity, int timestamp)
{
	Incident* inc = new Incident(id, junctionId, category, severity, timestamp);
	incidents.insert(id, inc);
	hash.insert(id, inc);
}

// Section 6: "ERROR line <n>: <reason>". Nothing is changed and the script continues.
void CityGrid::error(int lineNo, const string& reason) const
{
	cout << "ERROR line " << lineNo << ": " << reason << endl;
}

// Section 3.3 / 3.5: load junctions. Blank lines skipped (line numbers still count them).
// Validation order: field count, ID, name, type, duplicate. Print ERROR per rejected line and a LOAD summary.
void CityGrid::loadJunctions(istream& in, const string& fileName)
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

// Section 3.4 / 3.5: load incidents. Validation order: field count, incident ID, junction ID, category,
// severity, timestamp, duplicate incident ID, junction exists. Every loaded incident is REPORTED.
void CityGrid::loadIncidents(istream& in, const string& fileName)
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

// Section 3.6: skip blank lines and comment lines (first non-blank char is #) silently;
// for every command print "> " + trimmed line, then run it. Line numbers count every physical line.
void CityGrid::runScript(istream& in)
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

// Section 6: checks in order: known command, argument count, then command-specific checks.
// The program never stops because of a bad command.
void CityGrid::execute(const string& line, int lineNo)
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

// Section 5 CITY_ADD / Section 6: invalid junction ID, invalid name (contains |), invalid type,
// then duplicate junction ID. Section 7.6: O(log n).
void CityGrid::cityAdd(string t[], int lineNo)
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

// Section 5 CITY_FIND / Section 6: invalid junction ID, then junction <id> not found. Section 7.6: O(log n).
void CityGrid::cityFind(string t[], int lineNo)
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

// Section 5 INC_REPORT / Section 6: argument checks left to right (incident ID, junction ID, category, severity,
// timestamp), then duplicate incident ID (hash), then junction <id> not found (AVL).
// Section 7.6: O(h + log n) + O(1) average.
void CityGrid::incReport(string t[], int lineNo)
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

// Section 5 INC_FIND / Section 6: must use the hash table. Invalid incident ID, then incident <id> not found.
// Section 7.6: O(1) average.
void CityGrid::incFind(string t[], int lineNo)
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

// Section 4 / 5 INC_CLOSE: if PENDING remove it from the heap first, then from the hash table, then from the BST
// (which frees the object). After closing, the ID behaves like one that never existed.
// Section 7.6: O(n) heap search + O(log n) + O(h) + O(1) average.
void CityGrid::incClose(string t[], int lineNo)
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

// Section 5 REQUEST / Section 6: invalid incident ID, incident <id> not found, then incident <id> is already PENDING.
// Changes REPORTED to PENDING and inserts into the heap. Section 7.6: O(1) average lookup + O(log n) insert.
void CityGrid::request(string t[], int lineNo)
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

// Section 5 PRIORITY_NEXT: show the top incident without removing it; "NO PENDING INCIDENTS" if empty (not an error).
// Section 7.6: O(1).
void CityGrid::priorityNext()
{
	Incident* inc = nullptr;
	if (!heap.peek(inc))
		cout << "NO PENDING INCIDENTS" << endl;
	else
		printIncident(inc);
}

// Section 5 PRIORITY_SERVE: extract-max from the heap, then close it (hash delete, BST delete + free).
// "NO PENDING INCIDENTS" if empty. Section 7.6: O(log n) + O(h) + O(1) average.
void CityGrid::priorityServe()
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
