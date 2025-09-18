#include "ballCell.h"
#include "dummy.h"
#include <CUDA/Engine2DMultiCUDASmart.cu>
#include <CUDA/Space2DMultiCUDASmart.cu>
#include <Model2D.h>
#include <chrono>
#include <iostream>
#include <math.h>
#include <thread>
#include <unistd.h>
#include <util.hpp>


int DIM_X;
int DIM_Y;

int centerX;
int centerY;

int radious;

int centerX_2;
int centerY_2;
int radious_2;

double time_start, time_end;
const int dummyIteration = 100; 
int stepLB = 50;

using namespace std;
int millisec = 1;

template <class S>
class Ball : public Model2D<BallCell, S, Ball<S>>
{
    
public:
    int dirX=1;
    int dirY=1;

    void init()
    {
        RangeCoord d = this->space->getDimension();
        for (int y = d.minY; y < d.maxY; y++)
        {
            for (int x = d.minX; x < d.maxX; x++)
            {
                int state = 0;
                if (sqrt(pow(x - centerX, 2) + pow(y - centerY, 2)) < radious)
                    state = 1;
                BallCell c(state);
                this->space->initCell(x, y, c);
            }
        }
    }

    OPENCALF void transitionFunction(int x, int y)
    {
	    BallCell cNeigh = this->space->getCell(x - dirX, y - dirY);
	    BallCell c = this->space->getCell(x, y);
        int tmp = c.getState();
        if(c.getState() == 1)
        {       
            dummycomputation(dummyIteration);
        }

	    c.setState(cNeigh.getState());
	    this->space->setCell(x, y, c);

    }

    void finalize()
    {
        cout << "finish " << endl;
    }
};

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

    DIM_Y = dimY;
    DIM_X = dimX;

    centerX = dimX / 2 - 50;
    centerY = dimY / 2 + 20;
    radious = dimX / 8;
    
    int NUMERO_STEP = nsteps;

    Space2DMultiCUDASmart<BallCell> spaceMPI(dimX, dimY, borderSizeX, borderSizeY, nNodeX, nNodeY, NUMERO_STEP, numDevices, outputFileName);

    Ball<Space2DMultiCUDASmart<BallCell>> ball;

	Engine2DMultiCUDASmart<BallCell, Space2DMultiCUDASmart<BallCell>, Ball<Space2DMultiCUDASmart<BallCell>>> engineCUDA;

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

	cout<<" "<<time_end - time_start<<" - ";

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
