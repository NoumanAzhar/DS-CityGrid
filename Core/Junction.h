#pragma once
#include <string>
using namespace std;

struct Junction
{
	int id;
	string name;
	string type;
	int index;

	Junction(int i = 0, const string& n = "", const string& t = "", int x = -1)
	{
		id = i;
		name = n;
		type = t;
		index = x;
	}
};
