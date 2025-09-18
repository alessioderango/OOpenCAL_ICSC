#include "Space2DPthreads.h"

template <typename T>
Space2DPthreads <T>::Space2DPthreads(Config * config, char* contextExecution)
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
Space2DPthreads <T>::Space2DPthreads(unsigned dimX, unsigned dimY, unsigned nThreadsX, unsigned nThreadsY, unsigned nsteps, char* outputFileName){
    init(dimX, dimY, nThreadsX, nThreadsY, nsteps, outputFileName);
}

template <typename T>
void Space2DPthreads<T>::init(unsigned dimX, unsigned dimY, unsigned nThreadsX, unsigned nThreadsY, unsigned nsteps, char* outputFileName){
    this->outputFileName = outputFileName;

    this->dimX = dimX;
    this->dimY = dimY;
    threadsRange = new RangeCoord[nThreadsX * nThreadsY];
    this->nSteps = nsteps;

    this->nThreadsX = nThreadsX;
    this->nThreadsY = nThreadsY;
    this->nThreads = nThreadsX * nThreadsY;

    matrixCurr = new T[dimX * dimY];
    matrixNext = new T[dimX * dimY];

    
    calculateThreadsRange();
    original = true;
}


template <class T>
Space2DPthreads<T>::Space2DPthreads(const Space2DPthreads<T> &space)
{
    this->outputFileName = space.outputFileName;

    this->dimX = space.dimX;
    this->dimY = space.dimY;
    threadsRange = space.threadsRange;
    this->nSteps = space.nSteps;

    this->nThreadsX = space.nThreadsX;
    this->nThreadsY = space.nThreadsY;
    this->nThreads = space.nThreadsX * space.nThreadsY;

    matrixCurr = space.matrixCurr;
    matrixNext = space.matrixNext;
    
    original = false;
}

template <typename T>
Space2DPthreads<T>::~Space2DPthreads(){
    if(!original)
        return;

    delete[] threadsRange;
    
    delete matrixCurr;
    delete[] matrixNext;
}

template <typename T>
void Space2DPthreads<T>::swap(){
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
void Space2DPthreads<T>::stampa(int step)
{
    for (int thId = 0; thId < nThreads; thId++)
    {
        FILE* f,*fInd;
        char path[128];

        char resultOutputFileName[256];
        strcpy(resultOutputFileName, "./Output/");
        strcat(resultOutputFileName, this->outputFileName);

        strcpy(path, resultOutputFileName);
        char rank[4];
        sprintf(rank, "%d", thId);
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
        int thXdim = threadsRange[thId].maxX-threadsRange[thId].minX;
        int thYdim = threadsRange[thId].maxY-threadsRange[thId].minY;

        fprintf(f, "%d-%d \n", thXdim, thYdim);
        
        for (int y = threadsRange[thId].minY; y < threadsRange[thId].maxY; y++) {
            for (int x = threadsRange[thId].minX; x < threadsRange[thId].maxX; x++) {	
                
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
}

template <typename T>
T &Space2DPthreads<T>::getCell(int x, int y)
{
    x = getToroidal(x, this->dimX);
    y = getToroidal(y, this->dimY);

    // debug togliere controllo per incrementare velocità
    if(x < 0 || y < 0 || x > dimX || y > dimY)
        printf("coordinate fuori!!!! tentato su --> [%d,%d] max --> [%d,%d]", x, y, dimX, dimY);

    return matrixCurr[i(x, y)];
}

template <typename T>
void Space2DPthreads<T> :: setCell(unsigned x, unsigned y, const T &value){
    matrixNext[i(x, y)] = value;
}

template <typename T>
void Space2DPthreads<T> :: initCell(unsigned x, unsigned y, const T &value){
    
    // debug togliere controllo per incrementare velocità
    if(x < 0 || y < 0 || x > dimX || y > dimY)
        printf("coordinate fuori!!!! tentato su --> [%d,%d] max --> [%d,%d]", x, y, dimX, dimY);
    
    matrixCurr[i(x, y)] = value;
    matrixNext[i(x, y)] = value;
}

template <typename T>
RangeCoord Space2DPthreads<T>::getDimension(){
    RangeCoord range;
    range.minX = 0;
    range.minY = 0;

    range.maxX = dimX;
    range.maxY = dimY;
    return range;
}

template <class T>
RangeCoord Space2DPthreads<T>::getThreadRange(int thId)
{
    return threadsRange[thId];
}

template <class T>
void Space2DPthreads<T>::calculateThreadsRange()
{
    int threadDimX, threadDimY;
    int offsetX, offsetY;

    for (int thId = 0; thId < nThreads; thId++)
    {
        // prima calcoliamo la dimensione dell'area di lavoro del thread
        threadDimX = dimX/nThreadsX;
        if ((thId % nThreadsX) < dimX % nThreadsX)
            threadDimX++;

        threadDimY = dimY / nThreadsY;
        if ((thId / nThreadsX) < dimY % nThreadsY)
            threadDimY++;

        // poi calcoliamo il punto da cui il thread inizia a "lavorare"
        int kx = dimX-((dimX/nThreadsX)*nThreadsX); 
        if(kx > (thId % nThreadsX))
            kx=(thId % nThreadsX);
        offsetX = (dimX / nThreadsX) * (thId % nThreadsX) + kx;

        int ky = dimY-((dimY/nThreadsY)*nThreadsY); 
        if(ky > (thId / nThreadsX))
            ky=(thId / nThreadsX);
        offsetY = (dimY / nThreadsY) * (thId / nThreadsX) + ky;

        // poi salviamo tutto in una struttura dati calcolando il punto finale di "lavoro"
        // come il punto iniziale più la dimensione dello spazio di lavoro
        threadsRange[thId].minX = offsetX;
        threadsRange[thId].minY = offsetY;
        threadsRange[thId].maxX = offsetX + threadDimX;
        threadsRange[thId].maxY = offsetY + threadDimY;
    }

    for (int thId = 0; thId < nThreads; thId++)
    {
        printf("thread %d X(%d,%d) Y(%d,%d)\n",thId,threadsRange[thId].minX,threadsRange[thId].maxX, threadsRange[thId].minY,threadsRange[thId].maxY);
        
    }
    
}

template <class T>
void Space2DPthreads<T>::startStep(int step)
{
    if(step == nSteps-1)
        stampa(step);
#ifndef NOOUTPUT
    if(this->visualize())
    	stampa(step);
#endif
}

template <class T>
unsigned Space2DPthreads<T>::getStepCorrente()
{
    return actualStep;
}

template <class T>
void Space2DPthreads<T>::setActualStep(unsigned step)
{
    actualStep = step;
}