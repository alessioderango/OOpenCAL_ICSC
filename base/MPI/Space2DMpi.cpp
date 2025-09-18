#ifndef SPACE2DMPI_CPP
#define SPACE2DMPI_CPP

#include <stdint.h>
#include "Space2DMpi.h"
#include <string.h>

using namespace std;



template <class T>
int Space2DMpi<T>::getRankFromCoords(int x, int y, int npX, int npY){
	 	 // to be fast, otherwise x=x%npX..
          int tmp = npX;
	 	 if(unidimX || unidimY){
            tmp = 1;
          }
	 		/*if(x<0) x=npX-1;
	 		if(y<0) y=npY-1;
	 		if(x>=npX) x=0;
	 		if(y>=npY) y=0;*/

             x=(x+npX)%npX;
             y=(y+npY)%npY;
	 		
	 	return (y*tmp)+x;
}


template <class T>
void Space2DMpi<T>::getNodeNeighbours()
{
    cout << "getNodeNeighbours myrank = " << myrank << " nNodeX = " << nNodeX << endl;

	int x = myrank % nNodeX;
	int y = myrank / nNodeX;
    //x=0,y=1
    
    nodeNeighs[N] = getRankFromCoords(x,(y-1),nNodeX,nNodeY); //(myrank - nNodeX + nprocs) % nprocs;
    nodeNeighs[NE] = getRankFromCoords((x+1),(y-1), nNodeX,nNodeY);// (myrank - nNodeX + 1 + nprocs) % nprocs;
    nodeNeighs[E] = getRankFromCoords((x+1),y,nNodeX,nNodeY);// (myrank + 1) % nprocs;
    nodeNeighs[SE] = getRankFromCoords((x+1),(y+1),nNodeX,nNodeY); //(myrank + nNodeX + 1) % nprocs;
    nodeNeighs[S] = getRankFromCoords(x,(y+1),nNodeX,nNodeY);//(myrank + nNodeX) % nprocs;
    nodeNeighs[SW] = getRankFromCoords((x-1),(y+1),nNodeX,nNodeY);// (myrank + nNodeX - 1) % nprocs;
    nodeNeighs[W] = getRankFromCoords((x-1),y,nNodeX,nNodeY);// (myrank - 1 + nprocs) % nprocs;
    nodeNeighs[NW] = getRankFromCoords((x-1),(y-1),nNodeX,nNodeY);// (myrank - nNodeX - 1 + nprocs) % nprocs;
    /*
    nodeNeighs[N] = (myrank - nNodeX + nprocs) % nprocs;
    nodeNeighs[NE] = (myrank - nNodeX + 1 + nprocs) % nprocs;
    nodeNeighs[E] = (myrank + 1) % nprocs;
    nodeNeighs[SE] = (myrank + nNodeX + 1) % nprocs;
    nodeNeighs[S] = (myrank + nNodeX) % nprocs;
    nodeNeighs[SW] = (myrank + nNodeX - 1) % nprocs;
    nodeNeighs[W] = (myrank - 1 + nprocs) % nprocs;
    nodeNeighs[NW] = (myrank - nNodeX - 1 + nprocs) % nprocs;
    */
}


template <class T>
void Space2DMpi<T>::swap()
{	
#ifdef DEEPUPDATE
    for (int y = 0; y < localDimTotY; y++) 
 	{
 	 	for (int x = 0; x < localDimTotX; x++)
    	{	
            regionCurr[i(x, y)] = regionNext[i(x, y)];
        }
    }
    // cout << "DEEP UPDATE" << endl;
#else
    T* temp = regionNext;
    regionNext = regionCurr;
    regionCurr = temp;
#endif


}

template <class T>
void Space2DMpi<T>::copyCurrToNext()
{	
#ifdef PRECOPY
    for (int y = 0; y < localDimTotY; y++) 
 	{
 	 	for (int x = 0; x < localDimTotX; x++)
    	{	
            regionNext[i(x, y)] = regionCurr[i(x, y)];
        }
    }
#endif
}

template <class T>
void Space2DMpi<T>::updateBorders()
{

    MPI_Status status[8];
	
	/***************SEND*****************/	
	
    if (!unidimY){
        unsigned char* bytePointerS1 =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
        MPI_Isend(bytePointerS1, 1, HorizontalBordDataType, nodeNeighs[N], N+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[N]);
        MPI_Request_free(&sendBord[N]);
        
        unsigned char* bytePointerS5 = (unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];  
        MPI_Isend(bytePointerS5, 1, HorizontalBordDataType, nodeNeighs[S], S+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[S]);
        MPI_Request_free(&sendBord[S]);
    }

    if (!unidimX){
        unsigned char* bytePointerS3 =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
        MPI_Isend(bytePointerS3, 1, VerticalBordDataType, nodeNeighs[E], E+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[E]);
        MPI_Request_free(&sendBord[E]);

        unsigned char* bytePointerS7 =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
        MPI_Isend(bytePointerS7, 1, VerticalBordDataType, nodeNeighs[W], W+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[W]);
        MPI_Request_free(&sendBord[W]);

    }

    if (!unidimX && !unidimY){
        unsigned char* bytePointerS2 =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
        MPI_Isend(bytePointerS2, 1, DiagonalBordDataType, nodeNeighs[NE], NE+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[NE]);
        MPI_Request_free(&sendBord[NE]);
     
        unsigned char* bytePointerS4 =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, localDimTotY - 2 * borderSizeY)];
        MPI_Isend(bytePointerS4, 1, DiagonalBordDataType, nodeNeighs[SE], SE+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[SE]);
        MPI_Request_free(&sendBord[SE]);

        unsigned char* bytePointerS6 =(unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];
        MPI_Isend(bytePointerS6, 1, DiagonalBordDataType, nodeNeighs[SW], SW+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[SW]);
        MPI_Request_free(&sendBord[SW]);

        unsigned char* bytePointerS8 =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
        MPI_Isend(bytePointerS8, 1, DiagonalBordDataType, nodeNeighs[NW], NW+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[NW]);
        MPI_Request_free(&sendBord[NW]);

    }
	/*****************RECV*****************/

    MPI_Request requests[8];
    if (!unidimY){
        unsigned char* bytePointerR1 = (unsigned char*)&regionCurr[i(borderSizeX, 0)];
        //MPI_Recv(bytePointerR1, 1, HorizontalBordDataType, nodeNeighs[N], S+EXCHBORDTAG, MPI_COMM_WORLD, &status[N]);
        MPI_Irecv(bytePointerR1, 1, HorizontalBordDataType, nodeNeighs[N], S+EXCHBORDTAG, MPI_COMM_WORLD, &requests[N]);
        
        unsigned char* bytePointerR8 = (unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - borderSizeY)];
        //MPI_Recv(bytePointerR8, 1, HorizontalBordDataType, nodeNeighs[S], N+EXCHBORDTAG, MPI_COMM_WORLD, &status[S]);
        MPI_Irecv(bytePointerR8, 1, HorizontalBordDataType, nodeNeighs[S], N+EXCHBORDTAG, MPI_COMM_WORLD, &requests[S]);

        if(unidimX)
        {
            MPI_Request req[2];
            req[0] = requests[N];
            req[1] = requests[S];
            MPI_Waitall(2, req, MPI_STATUSES_IGNORE);
        }
    }

    if (!unidimX){
        unsigned char* bytePointerR3 = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, borderSizeY)];
        //MPI_Recv(bytePointerR3, 1, VerticalBordDataType, nodeNeighs[E], W+EXCHBORDTAG, MPI_COMM_WORLD, &status[E]);
        MPI_Irecv(bytePointerR3, 1, VerticalBordDataType, nodeNeighs[E], W+EXCHBORDTAG, MPI_COMM_WORLD, &requests[E]);
        
        unsigned char* bytePointerR6 = (unsigned char*)&regionCurr[i(0, borderSizeY)];
        //MPI_Recv(bytePointerR6, 1, VerticalBordDataType, nodeNeighs[W], E+EXCHBORDTAG, MPI_COMM_WORLD, &status[W]);
        MPI_Irecv(bytePointerR6, 1, VerticalBordDataType, nodeNeighs[W], E+EXCHBORDTAG, MPI_COMM_WORLD, &requests[W]);

        if(unidimY)
        {
            MPI_Request req[2];
            req[0] = requests[E];
            req[1] = requests[W];
            MPI_Waitall(2, req, MPI_STATUSES_IGNORE);
        }
    }

    if (!unidimX && !unidimY){
        unsigned char* bytePointerR2 = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, 0)];
        //MPI_Recv(bytePointerR2, 1, DiagonalBordDataType, nodeNeighs[NE], SW+EXCHBORDTAG, MPI_COMM_WORLD, &status[NE]);
        MPI_Irecv(bytePointerR2, 1, DiagonalBordDataType, nodeNeighs[NE], SW+EXCHBORDTAG, MPI_COMM_WORLD, &requests[NE]);
        
        unsigned char* bytePointerR4 = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, localDimTotY - borderSizeY)];
        //MPI_Recv(bytePointerR4, 1, DiagonalBordDataType, nodeNeighs[SE], NW+EXCHBORDTAG, MPI_COMM_WORLD, &status[SE]);
        MPI_Irecv(bytePointerR4, 1, DiagonalBordDataType, nodeNeighs[SE], NW+EXCHBORDTAG, MPI_COMM_WORLD, &requests[SE]);
        
        unsigned char* bytePointerR5 = (unsigned char*)&regionCurr[i(0, localDimTotY - borderSizeY)];
        //MPI_Recv(bytePointerR5, 1, DiagonalBordDataType, nodeNeighs[SW], NE+EXCHBORDTAG, MPI_COMM_WORLD, &status[SW]);
        MPI_Irecv(bytePointerR5, 1, DiagonalBordDataType, nodeNeighs[SW], NE+EXCHBORDTAG, MPI_COMM_WORLD, &requests[SW]);
        
        unsigned char* bytePointerR7 = (unsigned char*)&regionCurr[i(0, 0)];
        //MPI_Recv(bytePointerR7, 1, DiagonalBordDataType, nodeNeighs[NW], SE+EXCHBORDTAG, MPI_COMM_WORLD, &status[NW]);
        MPI_Irecv(bytePointerR7, 1, DiagonalBordDataType, nodeNeighs[NW], SE+EXCHBORDTAG, MPI_COMM_WORLD, &requests[NW]);

        MPI_Waitall(8, requests, status);
    }
    
    

}



template <class T>
Space2DMpi<T>::Space2DMpi(Config * config, char* contextExecution)
{
    this->contextExecution = contextExecution;
    ConfigCategory* execContext = config->getConfigCategory("DISTRIBUTED");
    ConfigCategory* generalContext = config->getConfigCategory("GENERAL");

    init((intptr_t)generalContext->getConfigParameter("number_of_columns")->getValue(),
                     (intptr_t)generalContext->getConfigParameter("number_of_rows")->getValue(),
                     (intptr_t)execContext->getConfigParameter("border_size_x")->getValue(),
                     (intptr_t)execContext->getConfigParameter("border_size_y")->getValue(),
                     (intptr_t)execContext->getConfigParameter("number_node_x")->getValue(),
                     (intptr_t)execContext->getConfigParameter("number_node_y")->getValue(),
                     (intptr_t)generalContext->getConfigParameter("number_steps")->getValue(),
                     (char*)generalContext->getConfigParameter("output_file_name")->getValue()
                      );



}

template <class T>
Space2DMpi<T>::Space2DMpi(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, char* outputFileName)
{
    init(dimX, dimY, borderSizeX, borderSizeY, nNodeX, nNodeY, nsteps, outputFileName);
}

template <class T>
void Space2DMpi<T>::init(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, char* outputFileName)
{
    cout << "dimX " << dimX << endl;
    cout << "dimY " << dimY << endl;
    cout << "borderSizeX " << borderSizeX << endl;
    cout << "borderSizeY " << borderSizeY << endl;
    cout << "nNodeX " << nNodeX << endl;
    cout << "nNodeY " << nNodeY << endl;
    cout << "nsteps " << nsteps << endl;
    cout << "outputFileName " << outputFileName << endl;


    int argc =0;
    char** argv = new char*[0];

    MPI_Init(&argc, &argv);

    this->outputFileName = outputFileName;
    this->dimX = dimX;
    this->dimY = dimY;
    this->borderSizeX = borderSizeX;
    this->borderSizeY = borderSizeY;
    this->nNodeX = nNodeX;
    this->nNodeY = nNodeY;
    this->nsteps = nsteps;

    // printf("    this->outputFileName = %s; \n \\
    //             this->dimX = %d; \n \\
    //             this->dimY = %d; \n \\
    //             this->borderSizeX = %d; \n \\
    //             this->borderSizeY = %d; \n \\
    //             this->nNodeX = %d; \n \\
    //             this->nNodeY = %d; \n \\
    //             this->nsteps = %d;", 
    //             this->outputFileName,
    //             this->dimX,
    //             this->dimY,
    //             this->borderSizeX,
    //             this->borderSizeY,
    //             this->nNodeX,
    //             this->nNodeY,
    //             this->nsteps);


    this->unidimX = (this->nNodeX==1);
    this->unidimY = (this->nNodeY==1);
	 
	 if(unidimX)
	 	this->borderSizeX = 0;
	 if(unidimY)
	 	this->borderSizeY = 0;
    
   // localDimX = dimX / nNodeX;
   // localDimY = dimY / nNodeY;

    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Comm_size(MPI_COMM_WORLD, &nprocs);
    this->nprocs = nprocs;
    localDimX = dimX / nNodeX;
    if ((myrank % nNodeX) < dimX % nNodeX)
    localDimX++;

    localDimY = dimY / nNodeY;

    if ((myrank / nNodeX) < dimY % nNodeY)
    localDimY++;

    int kx = dimX-((dimX/nNodeX)*nNodeX); 
    if(kx > (myrank % nNodeX))
        kx=(myrank % nNodeX);

    offsetX = (dimX / nNodeX) * (myrank % nNodeX) + kx - this->borderSizeX;


    int ky = dimY-((dimY/nNodeY)*nNodeY); 
    if(ky > (myrank / nNodeX))
        ky=(myrank / nNodeX);
    offsetY = (dimY / nNodeY) * (myrank / nNodeX) + ky - this->borderSizeY;
    
    // cout << myrank << " offsetX = " << offsetX << endl;
    // cout << myrank << " offsetY = " << offsetY << endl;

    //offsetX = (myrank % nNodeX)*localDimX-this->borderSizeX;
    // offsetY = (myrank / nNodeX)*localDimY-this->borderSizeY;

    cout << " 333 myrank = " << myrank << " localDimX = " << localDimX <<  " localDimY = " << localDimY << " offsetY = " << offsetY << " offsetX = " << offsetX << endl;



   // offsetX = (myrank % nNodeX)*localDimX-this->borderSizeX;
   // offsetY = (myrank / nNodeX)*localDimY-this->borderSizeY;
    cout << "myrank = " << myrank << " nNodeX = " << nNodeX << endl;

    this->getNodeNeighbours();
    cout << " DOne getNodeNeighbours " << endl;
   
    // if(myrank == 0){
    // 	FILE* file_allegro;
    // 	char path_allegro[128];
    // 	strcpy(path_allegro, "./../../Graphics/graphics.txt");
    //     file_allegro = fopen(path_allegro, "w");
    //      std::cout << "Arrivo qui 1"<< std::endl;
    //       std::cout << "this->nprocs "<< this->nprocs <<std::endl;
    //       std::cout << "Arrivo qui 2"<< std::endl;

    //     fprintf(file_allegro, "NUMBER_OF_PROC: %d \n", this->nprocs);
       
	// 	fprintf(file_allegro, "DIMX: %d \n", this->dimX);
	// 	fprintf(file_allegro, "DIMY: %d \n", this->dimY);
	// 	fprintf(file_allegro, "DIMBORDERX: %d \n", this->borderSizeX);
	//  	fprintf(file_allegro, "DIMBORDERY: %d \n", this->borderSizeY);
        
	//  	fprintf(file_allegro, "NODEX: %d \n", this->nNodeX);
	//  	fprintf(file_allegro, "NODEY: %d \n", this->nNodeY);   
    // 	fprintf(file_allegro, "NSTEPS: %d \n", this->nsteps);
    // 	fprintf(file_allegro, "UniDimX: %d \n", this->unidimX);
    // 	fprintf(file_allegro, "UniDimY: %d \n", this->unidimY);
    //     fprintf(file_allegro, "FileName: %s \n", this->outputFileName);
    	
    // 	fclose(file_allegro);
    // }
    
    int sizeT = sizeof(T);
    
    //hdf5 = new HDF5<T>(dimX, dimY, nNodeX, nNodeY, unidimX, unidimY, myrank, nprocs, this->borderSizeX, this->borderSizeY, outputFileName);

    localDimTotX = localDimX + 2 * this->borderSizeX;
    localDimTotY = localDimY + 2 * this->borderSizeY;
    MPI_Type_vector(this->borderSizeY, localDimX*sizeT, localDimTotX*sizeT, MPI_BYTE, &HorizontalBordDataType);
    MPI_Type_vector(localDimY, this->borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &VerticalBordDataType);
    MPI_Type_vector(this->borderSizeY, this->borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &DiagonalBordDataType);
    MPI_Type_commit(&HorizontalBordDataType);
    MPI_Type_commit(&VerticalBordDataType);
    MPI_Type_commit(&DiagonalBordDataType);
    
    regionCurr = new T[localDimTotX * localDimTotY];
    regionNext = new T[localDimTotX * localDimTotY];
    cout << " DOne territory " << endl;
  
}

template <class T>
T &Space2DMpi<T>::getCell(int x, int y)
{
    if (unidimX)
        x=getToroidal(x, dimX);//(x+dimX)%dimX;
    if (unidimY)
        y=getToroidal(y, dimY);//(y+dimY)%dimY;
    int xl = x-offsetX;
    int yl = y-offsetY;
    if (xl<0 || yl<0 || xl>=localDimTotX || yl>=localDimTotY){
        cout << "coordinate fuori!!!!-->(" << x << "," << y << ") loc("<<xl<<","<<yl<<") in " << myrank<<endl;
        exit(0);
    }
#ifdef PRECOPY
    if(x == xCurrent && y == yCurrent)
    {
        return regionNext[i(x-offsetX, y-offsetY)];
    }
#endif
    return regionCurr[i(x-offsetX, y-offsetY)];
}

template <class T>
void Space2DMpi<T>::setCell(int x, int y, const T &value)
{	
   regionNext[i(x-offsetX, y-offsetY)]=value;
}

template <class T>
void Space2DMpi<T>::initCell(int x, int y, const T &value)
{
    int minX = offsetX+borderSizeX;
    int minY = offsetY+borderSizeY;
    int supX = minX+localDimX;
    int supY = minY+localDimY;
	
    if (x>=minX && x<supX && y>=minY && y<supY){
      regionCurr[i(x-offsetX, y-offsetY)] = value;
      regionNext[i(x-offsetX, y-offsetY)] = value;
    }
}


template <class T>
void Space2DMpi<T>::stampa(int step)
{
    

    FILE* f,*fInd;
    char path[128];

    char resultOutputFileName[256];
    strcpy(resultOutputFileName, "./Output/");
    strcat(resultOutputFileName, this->outputFileName);
    
    strcpy(path, resultOutputFileName);
    char rank[4];
    sprintf(rank, "%d", myrank);
    strcat(path, rank);

    // char stepS[4];
    // sprintf(stepS, "%d", step);
    // strcat(path, stepS);

    char pathIndex[128]; 
    strcpy(pathIndex,path);
    strcat(path, ".txt");
    strcat(pathIndex, "_index.txt");
    if (step == 0)
    {
        remove(path);
        remove(pathIndex);
    }
    
    f = fopen(path, "a");
    fInd = fopen(pathIndex, "a");
    fprintf(f, "----%d-------------------------------\n", step);
    fprintf(fInd,"%d %ld\n", step, ftell(f));
    fprintf(f, "%d-%d \n", localDimX, localDimY);
    for (int y = 0; y < localDimTotY; y++) 
 	{
 	 	for (int x = 0; x < localDimTotX; x++)
    	{	
            char* str = (regionCurr[i(x, y)]).T::stringEncoding();
            fprintf(f, "%s ", str);
            delete[] str;
        }
        fprintf(f, "\n");
    }

    fprintf(f, "-----------------------------------\n");
    fclose(f);
    fclose(fInd);
    

}


template <class T>
RangeCoord Space2DMpi<T>::getRange(){
    RangeCoord range;
    range.minX = offsetX+borderSizeX;
    range.minY = offsetY+borderSizeY;
    range.maxX = offsetX+localDimX+borderSizeX-1;
    range.maxY = offsetY+localDimY+borderSizeY-1;
	return range;
}

template <class T>
RangeCoord Space2DMpi<T>::getDimension(){
    RangeCoord range;
    range.minX = 0;
    range.minY = 0;
    range.maxX = dimX;
    range.maxY = dimY;
	return range;
}

template <class T>
Space2DMpi<T>::~Space2DMpi()
{
    MPI_Barrier(MPI_COMM_WORLD);
   // cout << "distructor" << endl;
    MPI_Type_free(&HorizontalBordDataType);
    MPI_Type_free(&VerticalBordDataType);
    MPI_Type_free(&DiagonalBordDataType);

    

    delete [] regionCurr;
    delete [] regionNext;
    
    // for (int i = 0; i < 8; ++i)
    // {
    // 	MPI_Request_free(&sendBord[i]);
    // 	// MPI_Request_free(&status[i]);
    // }

    MPI_Finalize();
}

template <class T>
int Space2DMpi<T>::getStepCorrente(){
	return stepCorrente;
}

template <class T>
void Space2DMpi<T>::setStepCorrente(int step){
	stepCorrente = step;
}



//#include "../Models/Life/Parameter.h"
// #include "../Models/SciddicaT/Parameter.h"
// template class Space2DMpi<Parameter>;




//  int main(int argc, char *argv[])
//  {

//      MPI_Init(&argc, &argv);
//      int dimX = atoi(argv[1]);
//      int dimY = atoi(argv[2]);
//      int borderSizeX = atoi(argv[3]);
//      int borderSizeY = atoi(argv[4]);
//      int nNodeX = atoi(argv[5]);
//      int nNodeY = atoi(argv[6]);
//      int nsteps = atoi(argv[7]);

//      Space2DMpi<double> s(dimX, dimY, borderSizeX, borderSizeY, nNodeX, nNodeY, nsteps);
//      s.start();

//      return 0;
//  }

#endif