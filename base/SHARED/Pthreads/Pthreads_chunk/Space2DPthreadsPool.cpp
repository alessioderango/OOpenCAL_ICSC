#include "Space2DPthreadsPool.h"

template <typename T>
Space2DPthreadsPool<T>::Space2DPthreadsPool(Config * config, char* contextExecution)
{
    this->contextExecution = contextExecution;
    ConfigCategory* execContext = config->getConfigCategory("DISTRIBUTED");
    ConfigCategory* generalContext = config->getConfigCategory("GENERAL");

    init((intptr_t)generalContext->getConfigParameter("number_of_columns")->getValue(),
                     (intptr_t)generalContext->getConfigParameter("number_of_rows")->getValue(),
                     (intptr_t)execContext->getConfigParameter("number_node_x")->getValue(),
                     (intptr_t)execContext->getConfigParameter("number_node_y")->getValue(),
                     (intptr_t)generalContext->getConfigParameter("number_steps")->getValue(),
                     (char*)generalContext->getConfigParameter("output_file_name")->getValue()
                      );
}

template <typename T>
Space2DPthreadsPool<T>::Space2DPthreadsPool(unsigned dimX, unsigned dimY, unsigned nThreadsX, unsigned nThreadsY, unsigned nsteps, char* outputFileName){
    init(dimX, dimY, nThreadsX, nThreadsY, nsteps, outputFileName);
}

template <typename T>
void Space2DPthreadsPool<T>::init(unsigned dimX, unsigned dimY, unsigned nThreadsX, unsigned nThreadsY, unsigned nsteps, char* outputFileName){
    this->outputFileName = outputFileName;

    this->dimX = dimX;
    this->dimY = dimY;

    
    this->nSteps = nsteps;

    this->nThreadsX = nThreadsX;
    this->nThreadsY = nThreadsY;
    this->nThreads = nThreadsX * nThreadsY;

    matrixCurr = new T[dimX * dimY];
    matrixNext = new T[dimX * dimY];

}    
    


template <typename T>
Space2DPthreadsPool<T>::~Space2DPthreadsPool(){
    delete[] matrixCurr;
    delete[] matrixNext;
}

template <typename T>
void Space2DPthreadsPool<T>::swap(){
    // if DEEPUPDATE is defined all the "matrixNext" is copied in "matrixCurr"
#ifdef DEEPUPDATE
    for (int y = 0; y < dimY; y++) 
 	{
 	 	for (int x = 0; x < dimX; x++)
    	{	
            matrixCurr[i(x, y)] = matrixNext[i(x, y)];
        }
    }
#else
    // or the pointer of the two matrix ar swapped obtaining the same result but 
    // without coping
    T* temp = matrixCurr;
    matrixCurr = matrixNext;
    matrixNext = temp;
#endif

}

template <class T>
void Space2DPthreadsPool<T>::stampa(int step)
{
    
        FILE* f,*fInd;
        char path[128];

        char resultOutputFileName[256];
        strcpy(resultOutputFileName, "./Output/");
        strcat(resultOutputFileName, this->outputFileName);

        strcpy(path, resultOutputFileName);
        char rank[4];
        sprintf(rank, "%d", 0);
        strcat(path, rank);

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
        int thXdim = dimX;
        int thYdim = dimY;

        fprintf(f, "%d-%d \n", thXdim, thYdim);

        for (int y = 0; y < dimY; y++) {
            for (int x = 0; x < dimX; x++) {	
                
                char* str = (matrixCurr[i(x, y)]).T::stringEncoding();
                
                fprintf(f, "%s ", str);
                delete[] str;
            }
            fprintf(f, "\n");
        }

        fprintf(f, "-----------------------------------\n");
        fclose(f);
        fclose(fInd);
        
    
}

template <typename T>
T &Space2DPthreadsPool<T>::getCell(int x, int y)
{
    x = getToroidal(x, this->dimX);
    y = getToroidal(y, this->dimY);

    // debug togliere controllo per incrementare velocità
    if(x < 0 || y < 0 || x > dimX || y > dimY)
        printf("coordinate fuori!!!! tentato su --> [%d,%d] max --> [%d,%d]", x, y, dimX, dimY);

    return matrixCurr[i(x, y)];
}

template <typename T>
void Space2DPthreadsPool<T> :: setCell(unsigned x, unsigned y, const T &value){
    matrixNext[i(x, y)] = value;
}

template <typename T>
void Space2DPthreadsPool<T> :: initCell(unsigned x, unsigned y, const T &value){
    
    // debug togliere controllo per incrementare velocità
    if(x < 0 || y < 0 || x > dimX || y > dimY)
        printf("coordinate fuori!!!! tentato su --> [%d,%d] max --> [%d,%d]", x, y, dimX, dimY);
    
    matrixCurr[i(x, y)] = value;
    matrixNext[i(x, y)] = value;
}

template <typename T>
RangeCoord Space2DPthreadsPool<T>::getDimension(){
    RangeCoord range;
    range.minX = 0;
    range.minY = 0;

    range.maxX = dimX;
    range.maxY = dimY;
    return range;
}

template <class T>
void Space2DPthreadsPool<T>::startStep(int step)
{
    if(step == nSteps-1)
        stampa(step);
#ifndef NOOUTPUT
    if(this->visualize())
    	stampa(step);
#endif
}

template <class T>
unsigned Space2DPthreadsPool<T>::getStepCorrente()
{
    return actualStep;
}

template <class T>
void Space2DPthreadsPool<T>::setActualStep(unsigned step)
{
    actualStep = step;
}