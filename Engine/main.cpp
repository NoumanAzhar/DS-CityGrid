#include <iostream>
#include <fstream>
#include "CityGrid.h"
using namespace std;

// Section 3.1: citygrid <junctions file> <incidents file> <script file>.
// Wrong argument count: print USAGE and exit 1. Files are opened in order junctions, incidents, script;
// if one cannot be opened print "FATAL: cannot open <file>" and exit 1.
// Processing order: load junctions, load incidents, run script, free memory, exit 0.
// Section 7.7: parsing is in the engine, not here; all output goes to std::cout.
int main(int argc , char* argv [])
{
	if ( argc != 4 )
	{
		cout << "USAGE: citygrid <junctions file> <incidents file> <script file>" << endl;
		return 1;
	}
	ifstream junctionsFile(argv [1]);
	if ( !junctionsFile.is_open() )
	{
		cout << "FATAL: cannot open " << argv [1] << endl;
		return 1;
	}
	ifstream incidentsFile(argv [2]);
	if ( !incidentsFile.is_open() )
	{
		cout << "FATAL: cannot open " << argv [2] << endl;
		return 1;
	}
	ifstream scriptFile(argv [3]);
	if ( !scriptFile.is_open() )
	{
		cout << "FATAL: cannot open " << argv [3] << endl;
		return 1;
	}
	CityGrid grid;
	grid.loadJunctions(junctionsFile , argv [1]);
	grid.loadIncidents(incidentsFile , argv [2]);
	grid.runScript(scriptFile);
	return 0;
}
