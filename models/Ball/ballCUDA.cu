#include <iostream>
#include "Ball.h"
//#include "../../Model2D.h"
#include "../../base/CUDA/Engine2DCUDA.cu"
#include "../../base/CUDA/Space2DCUDA.cu"
#include "../../base/util.hpp"
//#include "ballCell.h"
//#include "dummy.h"
#include <unistd.h>
#include <math.h>
#include <chrono>
#include <thread>
using namespace std;

void readConfigurationFile(int infoFromFile[8], char *outputFileName)
{
    char str[999];
    int n = 0;
    FILE *file;
    file = fopen("Configuration.txt", "r");
    if (file)
    {
        int i = 1;
        while (fscanf(file, "%s", str) != EOF && i <= 16)
        {
            if (i % 2 == 0)
                infoFromFile[n++] = atoi(str);
            ++i;
        }

        int x = fscanf(file, "%s", str);
        int y = fscanf(file, "%s", str);
        strcpy(outputFileName, str);
        fclose(file);
    }
}

void createOutputDir()
{
   std::string cmd = "mkdir -p ./Output";
   std::cout << " cmd " << cmd << std::endl;
   system(cmd.c_str());
}

int main(int argc, char *argv[])
{
    int infoFromFile[8];
    char *outputFileName = new char[256];
    readConfigurationFile(infoFromFile, outputFileName);

    int dimX = infoFromFile[0]; //numero colonne
    int dimY = infoFromFile[1]; //numero righe
    int borderSizeX = infoFromFile[2];
    int borderSizeY = infoFromFile[3];
    int numBorders = infoFromFile[4];
    int nNodeX = infoFromFile[5];
    int nNodeY = infoFromFile[6];
    int nsteps = infoFromFile[7];

    int numDevices = -1;
    if(argc == 7)
		numDevices = atoi(argv[6]);

    createOutputDir();

    int DIM_Y = dimY;
    int DIM_X = dimX;

    //centerX = dimX / 2;
    //centerY = dimY / 2 + 20;
    //radious = dimX / 8;
    
    int NUMERO_STEP = nsteps;

    Space2DCUDA<BallCell> spaceMPI(dimX, dimY, NUMERO_STEP, outputFileName);

    Ball<Space2DCUDA<BallCell>> ball;

	Engine2DCUDA<BallCell, Space2DCUDA<BallCell>, Ball<Space2DCUDA<BallCell>>> engineCUDA;

    engineCUDA.setModel(&ball);
    engineCUDA.setSpace(&spaceMPI);
    engineCUDA.setNsteps(NUMERO_STEP);

    ball.setSpace(&spaceMPI);

	util::Timer cl_timer;
    engineCUDA.start();
	ball.finalize();
	cudaDeviceSynchronize();
    double cl_time = static_cast<double>(cl_timer.getTimeMilliseconds()) / 1000.0;
    printf("Elapsed time: %lf [s]\n", cl_time);

    // SpaceEngine2DCUDA<BallCell, Ball> spaceEngine(dimX, dimY, NUMERO_STEP, outputFileName);

    // Ball ball;
    // ball.setSpace(&spaceEngine);

    // spaceEngine.setModel(&ball);
    // spaceEngine.setSpace(&spaceEngine);
    // //spaceEngine.setNsteps(NUMERO_STEP);
    // spaceEngine.start();

    delete[] outputFileName;

    return 0;
}
