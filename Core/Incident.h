#pragma once
#include <string>
using namespace std;

struct Incident
{
	int id;
	int junctionId;
	string category;
	int severity;
	int timestamp;
	string status;

	Incident(int i, int j, const string& c, int s, int t) 
	{
		id = i;
		junctionId = j;
		category = c;
		severity = s;
		timestamp = t;
		status = "REPORTED";
	}
};

inline bool higherPriority(Incident* a, Incident* b)
{
	if (a->severity != b->severity)
		return a->severity > b->severity;
	if (a->timestamp != b->timestamp)
		return a->timestamp < b->timestamp;
	return a->id < b->id;
}
