#include <iostream>
#include <stdlib.h>
using namespace std;

int main(int argc, char *argv[])
{	
	FILE *fptr;
	fptr = fopen("main.cpp","w");
	fprintf(fptr, "#include <allegro.h>\n");
	fprintf(fptr, "#include <iostream>\n");
	string s = "#include \"" + string(argv[1])+"\"\n";
	fprintf(fptr, s.c_str());
    fprintf(fptr, "#include \"visualizer.h\"\n");
    fprintf(fptr, "using namespace std;\n");
	fprintf(fptr, "int main(int argc, char *argv[])\n");
	fprintf(fptr, "{\n");
	string s1 = "visualizer<" + string(argv[2])+">(argc, argv);\n";
	fprintf(fptr, s1.c_str());
	fprintf(fptr, "		return 0;\n");
	fprintf(fptr, "}\n");
	fprintf(fptr, "END_OF_MAIN()\n");
	return 0;
}