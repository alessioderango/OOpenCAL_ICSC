#include <allegro.h>
#include <iostream>
#include "../models/Ball/BallCell.h"
#include "visualizer.h"
using namespace std;
int main(int argc, char *argv[])
{
visualizer<BallCell>(argc, argv);
		return 0;
}
END_OF_MAIN()
