#pragma once
#include <string>
using namespace std;

struct Junction
{
	int id;
	string name;
	string type;

	Junction(int i = 0, const string& n = "", const string& t = "")
	{
		id = i;
		name = n;
		type = t;
	}
};
