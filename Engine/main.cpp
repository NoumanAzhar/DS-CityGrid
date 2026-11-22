#include <iostream>
#include <fstream>
#include "CityGrid.h"
using namespace std;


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