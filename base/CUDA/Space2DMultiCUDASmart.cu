#include "Space2DMultiCUDASmart.h"
#include <string.h>
using namespace std;
using namespace multicudasmart2D;

template <class T>
Space2DMultiCUDASmart<T>::Space2DMultiCUDASmart(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, int numDevices,char* outputFileName)
{
    init( dimX,
          dimY, 
          borderSizeX, 
          borderSizeY, 
          nNodeX, 
          nNodeY, 
          nsteps, 
          numDevices,
          outputFileName);
}

template <class T>
Space2DMultiCUDASmart<T>::Space2DMultiCUDASmart(Config * config, char* contextExecution)
{
    this->contextExecution = contextExecution;
    ConfigCategory* execContext = config->getConfigCategory("DISTRIBUTED");
    ConfigCategory* generalContext = config->getConfigCategory("GENERAL");
    ConfigCategory* cudaExecContext = config->getConfigCategory("MULTICUDA");

    init((intptr_t)generalContext->getConfigParameter("number_of_columns")->getValue(),
                     (intptr_t)generalContext->getConfigParameter("number_of_rows")->getValue(),
                     (intptr_t)execContext->getConfigParameter("border_size_x")->getValue(),
                     (intptr_t)execContext->getConfigParameter("border_size_y")->getValue(),
                     (intptr_t)execContext->getConfigParameter("number_node_x")->getValue(),
                     (intptr_t)execContext->getConfigParameter("number_node_y")->getValue(),
                     (intptr_t)generalContext->getConfigParameter("number_steps")->getValue(),
                     (intptr_t)cudaExecContext->getConfigParameter("number_of_gpus_per_node")->getValue(),
                     (char*)generalContext->getConfigParameter("output_file_name")->getValue()
                      );
}

template <class T>
void Space2DMultiCUDASmart<T>::init(int dimX, int dimY, int borderSizeX, int borderSizeY, int nNodeX, int nNodeY, int nsteps, int numDevices,char* outputFileName)
{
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

    cout << " myrank = " << myrank << " localDimX = " << localDimX <<  " localDimY = " << localDimY << " offsetY = " << offsetY << " offsetX = " << offsetX << endl;
    
    getNodeNeighbours();
    
    int sizeT = sizeof(T);
    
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

    int blockSize = 16; 
    block_size.x = sqrt(blockSize);
    block_size.y = sqrt(blockSize);
    block_size.z = 1;

    grid_size.x = ceil(localDimTotX/(float)block_size.x);
    grid_size.y = ceil(localDimTotY/(float)block_size.y);
    grid_size.z = 1;
    cout << "block_size: " << block_size.x << ", " << block_size.y << endl;
    cout << "grid_size : " << grid_size.x << ", " << grid_size.y << endl;

    block_size_border.x = blockSize;
    block_size_border.y = 1;
    block_size_border.z = 1;

    int max = this->borderSizeX*2*(localDimY-2*this->borderSizeY);
    if((this->borderSizeY*2*localDimX) > max)
        max = (this->borderSizeY*2*localDimX);

    grid_size_border.x = ceil(max/(float)block_size_border.x);
    grid_size_border.y = 1;
    grid_size_border.z = 1;

    cout << "unidimY " << unidimY << " unidimX " << unidimX << endl;
    
    if(numDevices == -1)
              MPI_Comm_size( MPI_COMM_WORLD, &numDevices );
    int numTotalDevices= 0;
    cudaGetDeviceCount(&numTotalDevices);
    printf("numDevices %d , cudaGetDeviceCount %d, myrank.numDevices %d \n", numDevices, numTotalDevices, myrank%numDevices );
    cudaSetDevice(myrank%numDevices);

    cudaStreamCreate(&streamBorder);
    cudaStreamCreate(&streamInside);

    tI.startInnerX = 2*this->borderSizeX;
    tI.startInnerY = 2*this->borderSizeY;

    tI.endInnerX= tI.startInnerX+localDimX-2*this->borderSizeX;
    tI.endInnerY= tI.startInnerY+localDimY-2*this->borderSizeY;
    printf("HOST borderSizeX %d - borderSizeY %d \n", this->borderSizeX, this->borderSizeY);
    printf("HOST startInnerX %d - endInnerX %d \n", tI.startInnerX, tI.endInnerX);
    printf("HOST startInnerY %d - endInnerY %d \n", tI.startInnerY, tI.endInnerY);
    // cudaMalloc((void**)&d_spaceEngineCUDA, sizeof(int)); 
    // cudaMemcpy(dimX, dimX, sizeof(int), cudaMemcpyHostToDevice);

    //    cudaMemcpyToSymbol(this->dimX  , &(this->dimX), sizeof(int));
    //    cudaMemcpyToSymbol(this->dimY  , &(this->dimY), sizeof(int));
    //    cudaMemcpyToSymbol(this->d_nsteps, &(this->nsteps), sizeof(int)); 

}

template <class T>
int Space2DMultiCUDASmart<T>::getRankFromCoords(int x, int y, int npX, int npY){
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
void Space2DMultiCUDASmart<T>::getNodeNeighbours()
{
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
__device__ Space2DMultiCUDASmart<T>::Space2DMultiCUDASmart(int myrank, int dimX, int dimY, int localDimTotX, int localDimTotY, int borderSizeX, int borderSizeY, bool unidimX, bool unidimY, int nsteps, int offsetX, int offsetY, struct transInfo tI)
{
    this->localDimTotX = localDimTotX;
    this->localDimTotY = localDimTotY;
    this->borderSizeX = borderSizeX;
    this->borderSizeY = borderSizeY;
    this->unidimX = unidimX;
    this->unidimY = unidimY;
    this->nsteps = nsteps;
    this->myrank = myrank;
    this->offsetX = offsetX;    
    this->offsetY = offsetY;
    this->dimX = dimX;    
    this->dimY = dimY;
    this->tI = tI;
    this->localDimY = this->localDimTotY - 2*this->borderSizeY;
    this->localDimX = this->localDimTotX - 2*this->borderSizeX;
   
    // regionCurr = new T[dimX * dimY];
    // regionNext = new T[dimX * dimY];
}

template <class T>
__host__ __device__ T &Space2DMultiCUDASmart<T>::getCellTest(int x, int y)
{
    // x=getToroidal(x, dimX);//(x+dimX)%dimX;
    // y=getToroidal(y, dimY);//(y+dimY)%dimY;

    // #ifdef PRECOPY
    //     if(x == d_xCurrent && y == d_yCurrent)
    //     {
    //         return (T&) regionNext[i(x, y)];
    //     }
    // #endif
    return (T&) regionCurr[i(getToroidal(x, dimX), getToroidal(y, dimY))];
}

template <class T>
__host__ __device__ T &Space2DMultiCUDASmart<T>::getCell(int x, int y)
{
    if (unidimX)
      x=getToroidal(x, dimX);//(x+dimX)%dimX;
    if (unidimY)
      y=getToroidal(y, dimY);//(y+dimY)%dimY;

// #ifdef PRECOPY
//     if(x == d_xCurrent && y == d_yCurrent)
//     {
//         return (T&) regionNext[i(x, y)];
//     }
// #endif
    return (T&) regionCurr[i(x-offsetX, y-offsetY)];
}

template <class T>
__device__ void Space2DMultiCUDASmart<T>::setCell(int x, int y, const T &value)
{	
  //  T tmp = (T) regionNext[di(x, y)];
   (regionNext[i(x-offsetX, y-offsetY)])=value;
}

template <class T>
__host__ void Space2DMultiCUDASmart<T>::initCell(int x, int y, const T &value)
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
__host__ void Space2DMultiCUDASmart<T>::stampa(int step)
{
    cudaDeviceSynchronize();
    // Move data from device to host
    // cudaMemcpy(spaceEngineCUDA, d_spaceEngineCUDA, sizeof(Space2DMultiCUDASmart<T>), cudaMemcpyDeviceToHost);
    // cudaMemcpy(regionCurr, ((Space2DMultiCUDASmart<T>*)(d_spaceEngineCUDA))->regionCurr, dimX*dimY*sizeof(T), cudaMemcpyDeviceToHost);

    // cudaMemcpy(&(((Space2DMultiCUDASmart<T>*)d_spaceEngineCUDA)->regionCurr), &(regionCurr), sizeof(T*), cudaMemcpyDeviceToHost); 
    // cudaMemcpy(&(((Space2DMultiCUDASmart<T>*)d_spaceEngineCUDA)->regionNext), &(regionNext), sizeof(T*), cudaMemcpyDeviceToHost); 

    cudaMemcpy(regionCurr, d_regionCurr,  localDimTotX*localDimTotY*sizeof(T), cudaMemcpyDeviceToHost);
    //cudaMemcpy(regionNext, d_regionNext,  dimX*dimY*sizeof(T), cudaMemcpyDeviceToHost);
    // cout << "stampa " << step << endl;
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
    // cout << "stampa 2 " << step << endl;

    f = fopen(path, "a");
    fInd = fopen(pathIndex, "a");
    fprintf(f, "----%d-------------------------------\n", step);
    fprintf(fInd,"%d %ld\n", step, ftell(f));
    fprintf(f, "%d-%d \n", localDimX, localDimY);

    for (int y = 0; y < localDimTotY; y++) 
 	{
      for (int x = 0; x < localDimTotX; x++)
      {	
        //  cout << "x " << x <<" y " << y << " --> "<< regionCurr[i(x, y)].getState() << endl;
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
__host__ __device__ RangeCoord Space2DMultiCUDASmart<T>::getRange(){
  RangeCoord range;
  range.minX = borderSizeX;
  range.minY = borderSizeY;
  range.maxX = localDimTotX-borderSizeX-1;
  range.maxY = localDimTotY-borderSizeY-1;
return range;
}

template <class T>
__host__ __device__ RangeCoord Space2DMultiCUDASmart<T>::getDimension(){
  RangeCoord range;
  range.minX = 0;
  range.minY = 0;
  range.maxX = dimX;
  range.maxY = dimY;
return range;
}

template <class T>
Space2DMultiCUDASmart<T>::~Space2DMultiCUDASmart()
{
  MPI_Barrier(MPI_COMM_WORLD);
  // cout << "distructor" << endl;
  MPI_Type_free(&HorizontalBordDataType);
  MPI_Type_free(&VerticalBordDataType);
  MPI_Type_free(&DiagonalBordDataType);

  delete [] regionCurr;
  delete [] regionNext;

  MPI_Finalize();
}

template <class T>
__host__ __device__ int Space2DMultiCUDASmart<T>::getStepCorrente(){
return stepCorrente;
}

template <class T>
__host__ __device__ void Space2DMultiCUDASmart<T>::setStepCorrente(int step){
stepCorrente = step;
}

template <class T>
__host__ void Space2DMultiCUDASmart<T>::copyDevToHostBorders()
{
    int sizeT = sizeof(T);
	
	/***************SEND*****************/	

    if (!unidimY){

        unsigned char* bytePointerN   =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
        unsigned char* d_bytePointerN =(unsigned char*)&d_regionCurr[i(borderSizeX, borderSizeY)];

	    cudaMemcpy2DAsync(bytePointerN, localDimTotX*sizeT, d_bytePointerN, 
    	  localDimTotX*sizeT, localDimX*sizeT, borderSizeY, cudaMemcpyDeviceToHost, streamBorder);
 
        unsigned char* bytePointerS = (unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];  
        unsigned char* d_bytePointerS =(unsigned char*)&d_regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];

	    cudaMemcpy2DAsync(bytePointerS, localDimTotX*sizeT, d_bytePointerS, 
    	  localDimTotX*sizeT, localDimX*sizeT, borderSizeY, cudaMemcpyDeviceToHost, streamBorder);
    }

    if (!unidimX){

        unsigned char* bytePointerE   =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
        unsigned char* d_bytePointerE =(unsigned char*)&d_regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];

	    cudaMemcpy2DAsync(bytePointerE, localDimTotX*sizeT, d_bytePointerE, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, localDimY, cudaMemcpyDeviceToHost, streamBorder);

        unsigned char* bytePointerW   =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
        unsigned char* d_bytePointerW =(unsigned char*)&d_regionCurr[i(borderSizeX, borderSizeY)];

	    cudaMemcpy2DAsync(bytePointerW, localDimTotX*sizeT, d_bytePointerW, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, localDimY, cudaMemcpyDeviceToHost, streamBorder);
    }

    if (!unidimX && !unidimY){

        unsigned char* bytePointerNE =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
        unsigned char* d_bytePointerNE =(unsigned char*)&d_regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];

	    cudaMemcpy2DAsync(bytePointerNE, localDimTotX*sizeT, d_bytePointerNE, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyDeviceToHost, streamBorder);
     
        unsigned char* bytePointerSE   =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, localDimTotY - 2 * borderSizeY)];
        unsigned char* d_bytePointerSE =(unsigned char*)&d_regionCurr[i(localDimTotX - 2 * borderSizeX, localDimTotY - 2 * borderSizeY)];

	    cudaMemcpy2DAsync(bytePointerSE, localDimTotX*sizeT, d_bytePointerSE, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyDeviceToHost, streamBorder);

        unsigned char* bytePointerSW   =(unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];
        unsigned char* d_bytePointerSW =(unsigned char*)&d_regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];

	    cudaMemcpy2DAsync(bytePointerSW, localDimTotX*sizeT, d_bytePointerSW, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyDeviceToHost, streamBorder);

        unsigned char* bytePointerNW =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
        unsigned char* d_bytePointerNW =(unsigned char*)&d_regionCurr[i(borderSizeX, borderSizeY)];

	    cudaMemcpy2DAsync(bytePointerNW, localDimTotX*sizeT, d_bytePointerNW, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyDeviceToHost, streamBorder);
    }

}

template <class T>
__host__ void Space2DMultiCUDASmart<T>::sendBorders()
{
    int sizeT = sizeof(T);
	
	/***************SEND*****************/	

    if (!unidimY){

        unsigned char* bytePointerN   =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];

        MPI_Isend(bytePointerN, 1, HorizontalBordDataType, nodeNeighs[N], N+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[N]);
        MPI_Request_free(&sendBord[N]);
        
        unsigned char* bytePointerS = (unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];  

        MPI_Isend(bytePointerS, 1, HorizontalBordDataType, nodeNeighs[S], S+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[S]);
        MPI_Request_free(&sendBord[S]);
    }

    if (!unidimX){

        unsigned char* bytePointerE   =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
  
        MPI_Isend(bytePointerE, 1, VerticalBordDataType, nodeNeighs[E], E+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[E]);
        MPI_Request_free(&sendBord[E]);

        unsigned char* bytePointerW   =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];

        MPI_Isend(bytePointerW, 1, VerticalBordDataType, nodeNeighs[W], W+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[W]);
        MPI_Request_free(&sendBord[W]);

    }

    if (!unidimX && !unidimY){

        unsigned char* bytePointerNE =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];

        MPI_Isend(bytePointerNE, 1, DiagonalBordDataType, nodeNeighs[NE], NE+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[NE]);
        MPI_Request_free(&sendBord[NE]);
     
        unsigned char* bytePointerSE   =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, localDimTotY - 2 * borderSizeY)];
       
        MPI_Isend(bytePointerSE, 1, DiagonalBordDataType, nodeNeighs[SE], SE+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[SE]);
        MPI_Request_free(&sendBord[SE]);

        unsigned char* bytePointerSW   =(unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];

        MPI_Isend(bytePointerSW, 1, DiagonalBordDataType, nodeNeighs[SW], SW+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[SW]);
        MPI_Request_free(&sendBord[SW]);

        unsigned char* bytePointerNW =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];

        MPI_Isend(bytePointerNW, 1, DiagonalBordDataType, nodeNeighs[NW], NW+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[NW]);
        MPI_Request_free(&sendBord[NW]);

    }
}

template <class T>
__host__ void Space2DMultiCUDASmart<T>::receiveBorders()
{
    int sizeT = sizeof(T);
    /*****************RECV*****************/

    if (!unidimY){

        unsigned char* bytePointerN = (unsigned char*)&regionCurr[i(borderSizeX, 0)];
        MPI_Irecv(bytePointerN, 1, HorizontalBordDataType, nodeNeighs[N], S+EXCHBORDTAG, MPI_COMM_WORLD, &requests[N]);
        
        unsigned char* bytePointerS = (unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - borderSizeY)];
        MPI_Irecv(bytePointerS, 1, HorizontalBordDataType, nodeNeighs[S], N+EXCHBORDTAG, MPI_COMM_WORLD, &requests[S]);
    }

    if (!unidimX){
        
        unsigned char* bytePointerE = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, borderSizeY)];
        MPI_Irecv(bytePointerE, 1, VerticalBordDataType, nodeNeighs[E], W+EXCHBORDTAG, MPI_COMM_WORLD, &requests[E]);
        
        unsigned char* bytePointerW = (unsigned char*)&regionCurr[i(0, borderSizeY)];
        MPI_Irecv(bytePointerW, 1, VerticalBordDataType, nodeNeighs[W], E+EXCHBORDTAG, MPI_COMM_WORLD, &requests[W]);

    }

    if (!unidimX && !unidimY){

        unsigned char* bytePointerNE = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, 0)];
        MPI_Irecv(bytePointerNE, 1, DiagonalBordDataType, nodeNeighs[NE], SW+EXCHBORDTAG, MPI_COMM_WORLD, &requests[NE]);
        
        unsigned char* bytePointerSE = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, localDimTotY - borderSizeY)];
        MPI_Irecv(bytePointerSE, 1, DiagonalBordDataType, nodeNeighs[SE], NW+EXCHBORDTAG, MPI_COMM_WORLD, &requests[SE]);
        
        unsigned char* bytePointerSW = (unsigned char*)&regionCurr[i(0, localDimTotY - borderSizeY)];
        MPI_Irecv(bytePointerSW, 1, DiagonalBordDataType, nodeNeighs[SW], NE+EXCHBORDTAG, MPI_COMM_WORLD, &requests[SW]);
        
        unsigned char* bytePointerNW = (unsigned char*)&regionCurr[i(0, 0)];
        MPI_Irecv(bytePointerNW, 1, DiagonalBordDataType, nodeNeighs[NW], SE+EXCHBORDTAG, MPI_COMM_WORLD, &requests[NW]);

    }
}

template <class T>
__host__ void Space2DMultiCUDASmart<T>::waitBorders()
{

    int sizeT = sizeof(T);
    /*****************RECV*****************/

    if (!unidimY && unidimX){

        MPI_Request req[2];
        req[0] = requests[N];
        req[1] = requests[S];
        MPI_Waitall(2, req, MPI_STATUSES_IGNORE);

    }

    if (!unidimX && unidimY){

        MPI_Request req[2];
        req[0] = requests[E];
        req[1] = requests[W];
        MPI_Waitall(2, req, MPI_STATUSES_IGNORE);

    }

    if (!unidimX && !unidimY){
         MPI_Waitall(8, requests, MPI_STATUSES_IGNORE);
    }
}

template <class T>
__host__ void Space2DMultiCUDASmart<T>::copyHostToDevBorders()
{

    int sizeT = sizeof(T);
    /*****************HostToDevBorders*****************/

    if(!unidimY)
    {

        unsigned char* bytePointerN   = (unsigned char*)&regionCurr[i(borderSizeX, 0)];
        unsigned char* d_bytePointerN = (unsigned char*)&d_regionCurr[i(borderSizeX, 0)];
        
        unsigned char* bytePointerS   = (unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - borderSizeY)];
        unsigned char* d_bytePointerS = (unsigned char*)&d_regionCurr[i(borderSizeX, localDimTotY - borderSizeY)];
	    cudaMemcpy2DAsync(d_bytePointerN, localDimTotX*sizeT, bytePointerN, 
    	   localDimTotX*sizeT, localDimX*sizeT, this->borderSizeY, cudaMemcpyHostToDevice, streamBorder);

	    cudaMemcpy2DAsync(d_bytePointerS, localDimTotX*sizeT, bytePointerS, 
    	   localDimTotX*sizeT, localDimX*sizeT, this->borderSizeY, cudaMemcpyHostToDevice, streamBorder);

    }

    if(!unidimX)
    {
        unsigned char* bytePointerE   = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, borderSizeY)];
        unsigned char* d_bytePointerE = (unsigned char*)&d_regionCurr[i(localDimTotX - borderSizeX, borderSizeY)];        
        unsigned char* bytePointerW   = (unsigned char*)&regionCurr[i(0, borderSizeY)];
        unsigned char* d_bytePointerW = (unsigned char*)&d_regionCurr[i(0, borderSizeY)];

	    cudaMemcpy2DAsync(d_bytePointerE, localDimTotX*sizeT, bytePointerE, 
    	   localDimTotX*sizeT, this->borderSizeX*sizeT, localDimY, cudaMemcpyHostToDevice, streamBorder);

	    cudaMemcpy2DAsync(d_bytePointerW, localDimTotX*sizeT, bytePointerW, 
    	   localDimTotX*sizeT, this->borderSizeX*sizeT, localDimY, cudaMemcpyHostToDevice, streamBorder);

    }

    if (!unidimX && !unidimY)
    {

        unsigned char* bytePointerNE = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, 0)];
        unsigned char* d_bytePointerNE = (unsigned char*)&d_regionCurr[i(localDimTotX - borderSizeX, 0)];
        
        unsigned char* bytePointerSE = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, localDimTotY - borderSizeY)];
        unsigned char* d_bytePointerSE = (unsigned char*)&d_regionCurr[i(localDimTotX - borderSizeX, localDimTotY - borderSizeY)];
        
        unsigned char* bytePointerSW = (unsigned char*)&regionCurr[i(0, localDimTotY - borderSizeY)];
        unsigned char* d_bytePointerSW = (unsigned char*)&d_regionCurr[i(0, localDimTotY - borderSizeY)];
        
        unsigned char* bytePointerNW = (unsigned char*)&regionCurr[i(0, 0)];
        unsigned char* d_bytePointerNW = (unsigned char*)&d_regionCurr[i(0, 0)];

	    cudaMemcpy2DAsync(d_bytePointerNE, localDimTotX*sizeT, bytePointerNE, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyHostToDevice, streamBorder);

	    cudaMemcpy2DAsync(d_bytePointerSE, localDimTotX*sizeT, bytePointerSE, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyHostToDevice, streamBorder);

	    cudaMemcpy2DAsync(d_bytePointerSW, localDimTotX*sizeT, bytePointerSW, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyHostToDevice, streamBorder);

	    cudaMemcpy2DAsync(d_bytePointerNW, localDimTotX*sizeT, bytePointerNW, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyHostToDevice, streamBorder);
    }
}



template <class T>
__host__ void Space2DMultiCUDASmart<T>::updateBorders()
{

    MPI_Status status[8];
    int sizeT = sizeof(T);
	
	/***************SEND*****************/	


    if (!unidimY){

        unsigned char* bytePointerN   =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
        unsigned char* d_bytePointerN =(unsigned char*)&d_regionCurr[i(borderSizeX, borderSizeY)];
        // DEVICE TO HOST MEMORY TRANSFER
	    cudaMemcpy2D(bytePointerN, localDimTotX*sizeT, d_bytePointerN, 
    	  localDimTotX*sizeT, localDimX*sizeT, borderSizeY, cudaMemcpyDeviceToHost);
	    // cudaMemcpy2D(bytePointerN, sizeT, d_bytePointerN, 
    	//   sizeT, borderSizeX*sizeT, localDimX, cudaMemcpyDeviceToHost);

        //MPI_Type_vector(this->borderSizeY, localDimX*sizeT, localDimTotX*sizeT, MPI_BYTE, &HorizontalBordDataType);

        MPI_Isend(bytePointerN, 1, HorizontalBordDataType, nodeNeighs[N], N+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[N]);
        MPI_Request_free(&sendBord[N]);
        
        unsigned char* bytePointerS = (unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];  
        unsigned char* d_bytePointerS =(unsigned char*)&d_regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];

        // DEVICE TO HOST MEMORY TRANSFER
	    cudaMemcpy2D(bytePointerS, localDimTotX*sizeT, d_bytePointerS, 
    	  localDimTotX*sizeT, localDimX*sizeT, borderSizeY, cudaMemcpyDeviceToHost);
	    // cudaMemcpy2D(bytePointerS, sizeT, d_bytePointerS, 
    	//   sizeT, borderSizeX*sizeT, localDimX, cudaMemcpyDeviceToHost);

        MPI_Isend(bytePointerS, 1, HorizontalBordDataType, nodeNeighs[S], S+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[S]);
        MPI_Request_free(&sendBord[S]);
    }

    if (!unidimX){
        // printf("unidimY = %d, unidimX = %d \n", unidimY, unidimX);

        unsigned char* bytePointerE   =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
        unsigned char* d_bytePointerE =(unsigned char*)&d_regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];

        // DEVICE TO HOST MEMORY TRANSFER
	    // cudaMemcpy2D(bytePointerE, localDimTotX*sizeT, d_bytePointerE, 
    	//    localDimTotX*sizeT, borderSizeX*sizeT, localDimY, cudaMemcpyDeviceToHost);
	    cudaMemcpy2D(bytePointerE, localDimTotX*sizeT, d_bytePointerE, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, localDimY, cudaMemcpyDeviceToHost);

        //MPI_Type_vector(localDimY, this->borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &VerticalBordDataType);

        MPI_Isend(bytePointerE, 1, VerticalBordDataType, nodeNeighs[E], E+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[E]);
        MPI_Request_free(&sendBord[E]);

        unsigned char* bytePointerW   =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
        unsigned char* d_bytePointerW =(unsigned char*)&d_regionCurr[i(borderSizeX, borderSizeY)];

        // DEVICE TO HOST MEMORY TRANSFER
	    cudaMemcpy2D(bytePointerW, localDimTotX*sizeT, d_bytePointerW, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, localDimY, cudaMemcpyDeviceToHost);

        MPI_Isend(bytePointerW, 1, VerticalBordDataType, nodeNeighs[W], W+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[W]);
        MPI_Request_free(&sendBord[W]);

    }

    if (!unidimX && !unidimY){

        //  MPI_Type_vector(this->borderSizeY, this->borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &DiagonalBordDataType);


        unsigned char* bytePointerNE =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];
        unsigned char* d_bytePointerNE =(unsigned char*)&d_regionCurr[i(localDimTotX - 2 * borderSizeX, borderSizeY)];

        // DEVICE TO HOST MEMORY TRANSFER
	    cudaMemcpy2D(bytePointerNE, localDimTotX*sizeT, d_bytePointerNE, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyDeviceToHost);

        MPI_Isend(bytePointerNE, 1, DiagonalBordDataType, nodeNeighs[NE], NE+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[NE]);
        MPI_Request_free(&sendBord[NE]);
     
        unsigned char* bytePointerSE   =(unsigned char*)&regionCurr[i(localDimTotX - 2 * borderSizeX, localDimTotY - 2 * borderSizeY)];
        unsigned char* d_bytePointerSE =(unsigned char*)&d_regionCurr[i(localDimTotX - 2 * borderSizeX, localDimTotY - 2 * borderSizeY)];

        // DEVICE TO HOST MEMORY TRANSFER
	    cudaMemcpy2D(bytePointerSE, localDimTotX*sizeT, d_bytePointerSE, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyDeviceToHost);

        MPI_Isend(bytePointerSE, 1, DiagonalBordDataType, nodeNeighs[SE], SE+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[SE]);
        MPI_Request_free(&sendBord[SE]);

        unsigned char* bytePointerSW   =(unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];
        unsigned char* d_bytePointerSW =(unsigned char*)&d_regionCurr[i(borderSizeX, localDimTotY - 2 * borderSizeY)];

        // DEVICE TO HOST MEMORY TRANSFER
	    cudaMemcpy2D(bytePointerSW, localDimTotX*sizeT, d_bytePointerSW, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyDeviceToHost);

        MPI_Isend(bytePointerSW, 1, DiagonalBordDataType, nodeNeighs[SW], SW+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[SW]);
        MPI_Request_free(&sendBord[SW]);

        unsigned char* bytePointerNW =(unsigned char*)&regionCurr[i(borderSizeX, borderSizeY)];
        unsigned char* d_bytePointerNW =(unsigned char*)&d_regionCurr[i(borderSizeX, borderSizeY)];

        // DEVICE TO HOST MEMORY TRANSFER
	    cudaMemcpy2D(bytePointerNW, localDimTotX*sizeT, d_bytePointerNW, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyDeviceToHost);

        MPI_Isend(bytePointerNW, 1, DiagonalBordDataType, nodeNeighs[NW], NW+EXCHBORDTAG, MPI_COMM_WORLD, &sendBord[NW]);
        MPI_Request_free(&sendBord[NW]);

    }
	/*****************RECV*****************/

    MPI_Request requests[8];
    if (!unidimY){

        

        unsigned char* bytePointerN = (unsigned char*)&regionCurr[i(borderSizeX, 0)];
        //MPI_Recv(bytePointerR1, 1, HorizontalBordDataType, nodeNeighs[N], S+EXCHBORDTAG, MPI_COMM_WORLD, &status[N]);
        MPI_Irecv(bytePointerN, 1, HorizontalBordDataType, nodeNeighs[N], S+EXCHBORDTAG, MPI_COMM_WORLD, &requests[N]);
        
        unsigned char* bytePointerS = (unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - borderSizeY)];
        //MPI_Recv(bytePointerR8, 1, HorizontalBordDataType, nodeNeighs[S], N+EXCHBORDTAG, MPI_COMM_WORLD, &status[S]);
        MPI_Irecv(bytePointerS, 1, HorizontalBordDataType, nodeNeighs[S], N+EXCHBORDTAG, MPI_COMM_WORLD, &requests[S]);

        if(unidimX)
        {
            MPI_Request req[2];
            req[0] = requests[N];
            req[1] = requests[S];
            MPI_Waitall(2, req, MPI_STATUSES_IGNORE);
        }

    }

    if (!unidimX){
        
        unsigned char* bytePointerE = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, borderSizeY)];
        //MPI_Recv(bytePointerR3, 1, VerticalBordDataType, nodeNeighs[E], W+EXCHBORDTAG, MPI_COMM_WORLD, &status[E]);
        MPI_Irecv(bytePointerE, 1, VerticalBordDataType, nodeNeighs[E], W+EXCHBORDTAG, MPI_COMM_WORLD, &requests[E]);
        
        unsigned char* bytePointerW = (unsigned char*)&regionCurr[i(0, borderSizeY)];
        //MPI_Recv(bytePointerR6, 1, VerticalBordDataType, nodeNeighs[W], E+EXCHBORDTAG, MPI_COMM_WORLD, &status[W]);
        MPI_Irecv(bytePointerW, 1, VerticalBordDataType, nodeNeighs[W], E+EXCHBORDTAG, MPI_COMM_WORLD, &requests[W]);

        if(unidimY)
        {
            MPI_Request req[2];
            req[0] = requests[E];
            req[1] = requests[W];
            MPI_Waitall(2, req, MPI_STATUSES_IGNORE);
        }
    }

    if (!unidimX && !unidimY){
       //  MPI_Type_vector(this->borderSizeY, this->borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &DiagonalBordDataType);


        unsigned char* bytePointerNE = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, 0)];
        //MPI_Recv(bytePointerR2, 1, DiagonalBordDataType, nodeNeighs[NE], SW+EXCHBORDTAG, MPI_COMM_WORLD, &status[NE]);
        MPI_Irecv(bytePointerNE, 1, DiagonalBordDataType, nodeNeighs[NE], SW+EXCHBORDTAG, MPI_COMM_WORLD, &requests[NE]);
        
        unsigned char* bytePointerSE = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, localDimTotY - borderSizeY)];
        //MPI_Recv(bytePointerR4, 1, DiagonalBordDataType, nodeNeighs[SE], NW+EXCHBORDTAG, MPI_COMM_WORLD, &status[SE]);
        MPI_Irecv(bytePointerSE, 1, DiagonalBordDataType, nodeNeighs[SE], NW+EXCHBORDTAG, MPI_COMM_WORLD, &requests[SE]);
        
        unsigned char* bytePointerSW = (unsigned char*)&regionCurr[i(0, localDimTotY - borderSizeY)];
        //MPI_Recv(bytePointerR5, 1, DiagonalBordDataType, nodeNeighs[SW], NE+EXCHBORDTAG, MPI_COMM_WORLD, &status[SW]);
        MPI_Irecv(bytePointerSW, 1, DiagonalBordDataType, nodeNeighs[SW], NE+EXCHBORDTAG, MPI_COMM_WORLD, &requests[SW]);
        
        unsigned char* bytePointerNW = (unsigned char*)&regionCurr[i(0, 0)];
        //MPI_Recv(bytePointerR7, 1, DiagonalBordDataType, nodeNeighs[NW], SE+EXCHBORDTAG, MPI_COMM_WORLD, &status[NW]);
        MPI_Irecv(bytePointerNW, 1, DiagonalBordDataType, nodeNeighs[NW], SE+EXCHBORDTAG, MPI_COMM_WORLD, &requests[NW]);

        MPI_Waitall(8, requests, status);


    }

    if(!unidimY)
    {

        unsigned char* bytePointerN   = (unsigned char*)&regionCurr[i(borderSizeX, 0)];
        unsigned char* d_bytePointerN = (unsigned char*)&d_regionCurr[i(borderSizeX, 0)];
        
        unsigned char* bytePointerS   = (unsigned char*)&regionCurr[i(borderSizeX, localDimTotY - borderSizeY)];
        unsigned char* d_bytePointerS = (unsigned char*)&d_regionCurr[i(borderSizeX, localDimTotY - borderSizeY)];
        //MPI_Type_vector(this->borderSizeY, localDimX*sizeT, localDimTotX*sizeT, MPI_BYTE, &HorizontalBordDataType);
	    cudaMemcpy2D(d_bytePointerN, localDimTotX*sizeT, bytePointerN, 
    	   localDimTotX*sizeT, localDimX*sizeT, this->borderSizeY, cudaMemcpyHostToDevice);

	    // cudaMemcpy2D(d_bytePointerN, sizeT, bytePointerN, 
    	//    sizeT, sizeT, localDimX, cudaMemcpyHostToDevice);

	    cudaMemcpy2D(d_bytePointerS, localDimTotX*sizeT, bytePointerS, 
    	   localDimTotX*sizeT, localDimX*sizeT, this->borderSizeY, cudaMemcpyHostToDevice);

	    // cudaMemcpy2D(d_bytePointerS, sizeT, bytePointerS, 
    	//    sizeT, sizeT, localDimX, cudaMemcpyHostToDevice);

    }

    if(!unidimX)
    {
        unsigned char* bytePointerE   = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, borderSizeY)];
        unsigned char* d_bytePointerE = (unsigned char*)&d_regionCurr[i(localDimTotX - borderSizeX, borderSizeY)];        
        unsigned char* bytePointerW   = (unsigned char*)&regionCurr[i(0, borderSizeY)];
        unsigned char* d_bytePointerW = (unsigned char*)&d_regionCurr[i(0, borderSizeY)];
        //MPI_Type_vector(localDimY, this->borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &VerticalBordDataType);

        // HOST TO DEVICE MEMORY TRANSFER
	    // cudaMemcpy2D(d_bytePointerE, localDimTotX*sizeT, bytePointerE, 
    	//    localDimTotX*sizeT, localDimX*sizeT, borderSizeY, cudaMemcpyHostToDevice);
	    cudaMemcpy2D(d_bytePointerE, localDimTotX*sizeT, bytePointerE, 
    	   localDimTotX*sizeT, this->borderSizeX*sizeT, localDimY, cudaMemcpyHostToDevice);

	    // cudaMemcpy2D(d_bytePointerW, localDimTotX*sizeT, bytePointerW, 
    	//    localDimTotX*sizeT, localDimX*sizeT, borderSizeY, cudaMemcpyHostToDevice);

	    cudaMemcpy2D(d_bytePointerW, localDimTotX*sizeT, bytePointerW, 
    	   localDimTotX*sizeT, this->borderSizeX*sizeT, localDimY, cudaMemcpyHostToDevice);

    }

    if (!unidimX && !unidimY)
    {

        unsigned char* bytePointerNE = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, 0)];
        unsigned char* d_bytePointerNE = (unsigned char*)&d_regionCurr[i(localDimTotX - borderSizeX, 0)];
        
        unsigned char* bytePointerSE = (unsigned char*)&regionCurr[i(localDimTotX - borderSizeX, localDimTotY - borderSizeY)];
        unsigned char* d_bytePointerSE = (unsigned char*)&d_regionCurr[i(localDimTotX - borderSizeX, localDimTotY - borderSizeY)];
        
        unsigned char* bytePointerSW = (unsigned char*)&regionCurr[i(0, localDimTotY - borderSizeY)];
        unsigned char* d_bytePointerSW = (unsigned char*)&d_regionCurr[i(0, localDimTotY - borderSizeY)];
        
        unsigned char* bytePointerNW = (unsigned char*)&regionCurr[i(0, 0)];
        unsigned char* d_bytePointerNW = (unsigned char*)&d_regionCurr[i(0, 0)];

        //MPI_Type_vector(this->borderSizeY, this->borderSizeX*sizeT, localDimTotX*sizeT, MPI_BYTE, &DiagonalBordDataType);  
	    cudaMemcpy2D(d_bytePointerNE, localDimTotX*sizeT, bytePointerNE, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyHostToDevice);

	    cudaMemcpy2D(d_bytePointerSE, localDimTotX*sizeT, bytePointerSE, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyHostToDevice);

	    cudaMemcpy2D(d_bytePointerSW, localDimTotX*sizeT, bytePointerSW, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyHostToDevice);

	    cudaMemcpy2D(d_bytePointerNW, localDimTotX*sizeT, bytePointerNW, 
    	   localDimTotX*sizeT, borderSizeX*sizeT, borderSizeY, cudaMemcpyHostToDevice);
    }
}