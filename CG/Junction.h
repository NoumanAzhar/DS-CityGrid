#pragma once
#include <string>
using namespace std;

// Section 4: a junction has an ID, a name and a type.
// Section 4: the AVL tree stores Junction values directly (no pointers needed).
struct Junction
{
	int id;
	string name;
	string type;

	// Default constructor is needed because the AVL template stores values.
	Junction(int i = 0, const string& n = "", const string& t = "") : id(i), name(n), type(t) {}
};
