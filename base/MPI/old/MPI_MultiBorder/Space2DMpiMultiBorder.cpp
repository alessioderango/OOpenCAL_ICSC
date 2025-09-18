#include "Space2DMpiMultiBorder.h"

using namespace std;

template <class T>
Space2DMpiMultiBorder<T>::Space2DMpiMultiBorder(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, int numBorders, char* outputFileName)  
{

    int argc =0;
   
    char** argv = new char*[0];

    MPI_Init(&argc, &argv);

    this->outputFileName = outputFileName;
    this->dimX = dimX;
    this->dimY = dimY;
    this->borderSizeX = borderSizeX * numBorders;
    this->borderSizeY = borderSizeY * numBorders;
    this->nNodeX = nNodeX;
    this->nNodeY = nNodeY;
    this->nsteps = nsteps;    
    this->numBorders = numBorders;
	 
    this->unidimX = (this->nNodeX==1);
    this->unidimY = (this->nNodeY==1);
	 
	 if(this->unidimX)
	 	this->borderSizeX = 0;
	 if(this->unidimY)
	 	this->borderSizeY = 0;
   
   // this->localDimX = this->dimX / this->nNodeX;
    //this->localDimY = this->dimY / this->nNodeY;

    MPI_Comm_rank(MPI_COMM_WORLD, &this->myrank);
    MPI_Comm_size(MPI_COMM_WORLD, &this->nprocs);


    this->localDimX = this->dimX / this->nNodeX;
    if ((this->myrank % this->nNodeX) < this->dimX % this->nNodeX)
    this->localDimX++;

    this->localDimY = this->dimY / this->nNodeY;

    if ((this->myrank / this->nNodeX) < this->dimY % this->nNodeY)
    this->localDimY++;

    this->offsetX = (this->myrank % this->nNodeX)*this->localDimX-this->borderSizeX;
    this->offsetY = (this->myrank / this->nNodeX)*this->localDimY-this->borderSizeY;
    
    
    this->getNodeNeighbours();
    
    if(this->myrank == 0){
    	FILE* f;
    	char path[128];
    	strcpy(path, "./../../Graphics/graphics.txt");
        f = fopen(path, "w");
        fprintf(f, "NUMBER_OF_PROC: %d \n", this->nprocs);
		fprintf(f, "DIMX: %d \n", this->dimX);
		fprintf(f, "DIMY: %d \n", this->dimY);
		fprintf(f, "DIMBORDERX: %d \n", this->borderSizeX);
	 	fprintf(f, "DIMBORDERY: %d \n", this->borderSizeY);
	 	fprintf(f, "NODEX: %d \n", this->nNodeX);
	 	fprintf(f, "NODEY: %d \n", this->nNodeY);   
    	fprintf(f, "NSTEPS: %d \n", this->nsteps);
    	fprintf(f, "UniDimX: %d \n", this->unidimX);
    	fprintf(f, "UniDimY: %d \n", this->unidimY);
      fprintf(f, "FileName %s \n", this->outputFileName);
    	
    	fclose(f);
    }
    
    int sizeT = sizeof(T);

    this->localDimTotX = this->localDimX + 2 * this->borderSizeX;
    this->localDimTotY = this->localDimY + 2 * this->borderSizeY;
    MPI_Type_vector(this->borderSizeY, this->localDimX*sizeT, this->localDimTotX*sizeT, MPI_BYTE, &this->HorizontalBordDataType);
    MPI_Type_vector(this->localDimY, this->borderSizeX*sizeT, this->localDimTotX*sizeT, MPI_BYTE, &this->VerticalBordDataType);
    MPI_Type_vector(this->borderSizeY, this->borderSizeX*sizeT, this->localDimTotX*sizeT, MPI_BYTE, &this->DiagonalBordDataType);
    MPI_Type_commit(&this->HorizontalBordDataType);
    MPI_Type_commit(&this->VerticalBordDataType);
    MPI_Type_commit(&this->DiagonalBordDataType);

    this->regionCurr = new T[this->localDimTotX * this->localDimTotY];
    this->regionNext = new T[this->localDimTotX * this->localDimTotY];
}

template <class T>
RangeCoord Space2DMpiMultiBorder<T>::getRange(int i){
 	
 	int borderSizeX_copy = this->borderSizeX/numBorders;
 	int borderSizeY_copy = this->borderSizeY/numBorders;
 	
	RangeCoord range;
	range.minX = this->offsetX + borderSizeX_copy * (i + 1);
	range.minY = this->offsetY + borderSizeY_copy * (i + 1);
	range.maxX = this->offsetX + this->localDimTotX - borderSizeX_copy * (i + 1) - 1;
	range.maxY = this->offsetY + this->localDimTotY - borderSizeY_copy * (i + 1) - 1;
	return range;
}

template <class T>
int Space2DMpiMultiBorder<T>::getNumBorders(){
	return this->numBorders;
}
