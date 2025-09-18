#include "Space2DMpiSmart.h"


using namespace std;



template <class T>
Space2DMpiSmart<T>::Space2DMpiSmart(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, char* outputFileName)
    : Space2DMpi<T>(dimX, dimY, borderSizeX, borderSizeY, nNodeX, nNodeY, nsteps, outputFileName)
{
}

template <class T>
Space2DMpiSmart<T>::Space2DMpiSmart(Config * config, char* contextExecution)
    : Space2DMpi<T>(config,contextExecution)
{
}

template <class T>
void Space2DMpiSmart<T>::sendBorder()
{	
    if (!this->unidimY){
        unsigned char* bytePointerS1 =(unsigned char*)&this->regionCurr[i(this->borderSizeX, this->borderSizeY)];
        MPI_Isend(bytePointerS1, 1, this->HorizontalBordDataType, this->nodeNeighs[this->N], this->N, MPI_COMM_WORLD, &this->sendBord[this->N]);
    
        unsigned char* bytePointerS5 = (unsigned char*)&this->regionCurr[i(this->borderSizeX, this->localDimTotY - 2 * this->borderSizeY)];  
    MPI_Isend(bytePointerS5, 1, this->HorizontalBordDataType, this->nodeNeighs[this->S], this->S, MPI_COMM_WORLD, &this->sendBord[this->S]);
    }

    if (!this->unidimX){
        unsigned char* bytePointerS3 =(unsigned char*)&this->regionCurr[i(this->localDimTotX - 2 * this->borderSizeX, this->borderSizeY)];
        MPI_Isend(bytePointerS3, 1, this->VerticalBordDataType, this->nodeNeighs[this->E], this->E, MPI_COMM_WORLD, &this->sendBord[this->E]);
        
       unsigned char* bytePointerS7 =(unsigned char*)&this->regionCurr[i(this->borderSizeX, this->borderSizeY)];
        MPI_Isend(bytePointerS7, 1, this->VerticalBordDataType, this->nodeNeighs[this->W], this->W, MPI_COMM_WORLD, &this->sendBord[this->W]);
    }

    if (!this->unidimX && !this->unidimY){
   
    unsigned char* bytePointerS2 =(unsigned char*)&this->regionCurr[i(this->localDimTotX - 2 * this->borderSizeX, this->borderSizeY)];
    MPI_Isend(bytePointerS2, 1, this->DiagonalBordDataType, this->nodeNeighs[this->NE], this->NE, MPI_COMM_WORLD, &this->sendBord[this->NE]);
    
    unsigned char* bytePointerS4 =(unsigned char*)&this->regionCurr[i(this->localDimTotX - 2 * this->borderSizeX, this->localDimTotY - 2 * this->borderSizeY)];
    MPI_Isend(bytePointerS4, 1, this->DiagonalBordDataType, this->nodeNeighs[this->SE], this->SE, MPI_COMM_WORLD, &this->sendBord[this->SE]);
    
    unsigned char* bytePointerS6 =(unsigned char*)&this->regionCurr[i(this->borderSizeX, this->localDimTotY - 2 * this->borderSizeY)];
    MPI_Isend(bytePointerS6, 1, this->DiagonalBordDataType, this->nodeNeighs[this->SW], this->SW, MPI_COMM_WORLD, &this->sendBord[this->SW]);
   
    unsigned char* bytePointerS8 =(unsigned char*)&this->regionCurr[i(this->borderSizeX, this->borderSizeY)];
    MPI_Isend(bytePointerS8, 1, this->DiagonalBordDataType, this->nodeNeighs[this->NW], this->NW, MPI_COMM_WORLD, &this->sendBord[this->NW]);

    }

}
 
template <class T>
void Space2DMpiSmart<T>::receiveBorder()
{
    MPI_Status status[8];

    if (!this->unidimY){
         unsigned char* bytePointerR1 = (unsigned char*)&this->regionCurr[i(this->borderSizeX, 0)];
        MPI_Recv(bytePointerR1, 1, this->HorizontalBordDataType, this->nodeNeighs[this->N], this->S, MPI_COMM_WORLD, &status[this->N]);
        
        unsigned char* bytePointerR8 = (unsigned char*)&this->regionCurr[i(this->borderSizeX, this->localDimTotY - this->borderSizeY)];
        MPI_Recv(bytePointerR8, 1, this->HorizontalBordDataType, this->nodeNeighs[this->S], this->N, MPI_COMM_WORLD, &status[this->S]);
    }

    if (!this->unidimX){
        unsigned char* bytePointerR3 = (unsigned char*)&this->regionCurr[i(this->localDimTotX - this->borderSizeX, this->borderSizeY)];
        MPI_Recv(bytePointerR3, 1, this->VerticalBordDataType, this->nodeNeighs[this->E], this->W, MPI_COMM_WORLD, &status[this->E]);
        
        unsigned char* bytePointerR6 = (unsigned char*)&this->regionCurr[i(0, this->borderSizeY)];
        MPI_Recv(bytePointerR6, 1, this->VerticalBordDataType, this->nodeNeighs[this->W], this->E, MPI_COMM_WORLD, &status[this->W]);
    }

    if (!this->unidimX && !this->unidimY){
        
        unsigned char* bytePointerR2 = (unsigned char*)&this->regionCurr[i(this->localDimTotX - this->borderSizeX, 0)];
        MPI_Recv(bytePointerR2, 1, this->DiagonalBordDataType, this->nodeNeighs[this->NE], this->SW, MPI_COMM_WORLD, &status[this->NE]);
    
        unsigned char* bytePointerR4 = (unsigned char*)&this->regionCurr[i(this->localDimTotX - this->borderSizeX, this->localDimTotY - this->borderSizeY)];
        MPI_Recv(bytePointerR4, 1, this->DiagonalBordDataType, this->nodeNeighs[this->SE], this->NW, MPI_COMM_WORLD, &status[this->SE]);
        
        unsigned char* bytePointerR5 = (unsigned char*)&this->regionCurr[i(0, this->localDimTotY - this->borderSizeY)];
        MPI_Recv(bytePointerR5, 1, this->DiagonalBordDataType, this->nodeNeighs[this->SW], this->NE, MPI_COMM_WORLD, &status[this->SW]);
    
        unsigned char* bytePointerR7 = (unsigned char*)&this->regionCurr[i(0, 0)];
        MPI_Recv(bytePointerR7, 1, this->DiagonalBordDataType, this->nodeNeighs[this->NW], this->SE, MPI_COMM_WORLD, &status[this->NW]);
        
        
    }
	 
	
    
}

// #include "../../Models/Life/Parameter.h"
// #include "../../Models/SciddicaT/Parameter.h"
// template class Space2DMpiSmart<Parameter>;
