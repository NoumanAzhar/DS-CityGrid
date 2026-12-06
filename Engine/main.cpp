#include <iostream>
#include <fstream>
#include "CityGrid.h"
using namespace std;


int main(int argc , char* argv [])
{
	if ( argc != 5 )
	{
		cout << "USAGE: citygrid <junctions file> <incidents file> <roads file> <script file>" << endl;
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
	ifstream roadsFile(argv [3]);
	if ( !roadsFile.is_open() )
	{
		cout << "FATAL: cannot open " << argv [3] << endl;
		return 1;
	}
	ifstream scriptFile(argv [4]);
	if ( !scriptFile.is_open() )
	{
		cout << "FATAL: cannot open " << argv [4] << endl;
		return 1;
	}
	CityGrid grid;
	grid.loadJunctions(junctionsFile , argv [1]);
	grid.loadIncidents(incidentsFile , argv [2]);
	grid.loadRoads(roadsFile , argv [3]);
	grid.runScript(scriptFile);
	return 0;
}
