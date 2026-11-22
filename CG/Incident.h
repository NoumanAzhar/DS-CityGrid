#pragma once
#include <string>
using namespace std;

// Section 4: an incident has ID, junction ID, category, severity, timestamp and status.
// Section 4: status is either REPORTED or PENDING.
// Section 4: each incident is ONE object allocated with new. The BST owns it,
// the hash table and the heap only store the same Incident* and never delete it.
struct Incident
{
	int id;
	int junctionId;
	string category;
	int severity;
	int timestamp;
	string status;

	// Section 3.4: every incident starts with status REPORTED.
	Incident(int i, int j, const string& c, int s, int t) : id(i), junctionId(j), category(c), severity(s), timestamp(t), status("REPORTED") {}
};

// Section 7.5: priority comparator. A is above B when A has higher severity;
// if equal, A has the smaller timestamp; if also equal, A has the smaller ID.
// IDs are unique so the order is always fully determined.
inline bool higherPriority(Incident* a, Incident* b)
{
	if (a->severity != b->severity)
		return a->severity > b->severity;
	if (a->timestamp != b->timestamp)
		return a->timestamp < b->timestamp;
	return a->id < b->id;
}
