#include "Space2DPthreadsSmart.h"

template <typename T>
Space2DPthreadsSmart <T>::Space2DPthreadsSmart(unsigned dimX, unsigned dimY, unsigned borderSizeX, unsigned borderSizeY, unsigned nThreadsX, unsigned nThreadsY, unsigned nsteps, char* outputFileName){
    init(dimX, dimY, borderSizeX, borderSizeY, nThreadsX, nThreadsY, nsteps, outputFileName);
}

template <typename T>
void Space2DPthreadsSmart<T>::init(unsigned dimX, unsigned dimY, unsigned borderSizeX, unsigned borderSizeY, unsigned nThreadsX, unsigned nThreadsY, unsigned nsteps, char* outputFileName){
    this->outputFileName = outputFileName;

    this->dimX = dimX;
    this->dimY = dimY;
    this->borderSizeX = borderSizeX;
    this->borderSizeY = borderSizeY;
    threadsSpaceInfo = new ThreadSpaceInfo[nThreadsX * nThreadsY];
    this->nSteps = nsteps;

    this->nThreadsX = nThreadsX;
    this->nThreadsY = nThreadsY;
    this->nThreads = nThreadsX * nThreadsY;

    matrixCurr = new T[dimX * dimY];
    matrixNext = new T[dimX * dimY];

    calculateThreadsRange();
    original = true;
}


template <typename T>
Space2DPthreadsSmart<T>::Space2DPthreadsSmart(Config * config, char* contextExecution)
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
Space2DPthreadsSmart<T>::Space2DPthreadsSmart(const Space2DPthreadsSmart<T> &space)
{
    this->outputFileName = space.outputFileName;

    this->dimX = space.dimX;
    this->dimY = space.dimY;
    this->borderSizeX = space.borderSizeX;
    this->borderSizeY = space.borderSizeY;
    threadsSpaceInfo = space.threadsSpaceInfo;
    this->nSteps = space.nSteps;

    this->nThreadsX = space.nThreadsX;
    this->nThreadsY = space.nThreadsY;
    this->nThreads = space.nThreadsX * space.nThreadsY;

    matrixCurr = space.matrixCurr;
    matrixNext = space.matrixNext;

    original = false;
}

template <class T>
Space2DPthreadsSmart<T>::~Space2DPthreadsSmart()
{
    if(!original)
        return;

    delete[] threadsSpaceInfo;

    delete[] matrixCurr;
    delete[] matrixNext;
}

template <typename T>
void Space2DPthreadsSmart<T>::swap(){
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
void Space2DPthreadsSmart<T>::stampa(int step)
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

        int thXdim = threadsSpaceInfo[thId].totTS.maxX - threadsSpaceInfo[thId].totTS.minX;
        int thYdim = threadsSpaceInfo[thId].totTS.maxY - threadsSpaceInfo[thId].totTS.minY;
        int thBeginX = threadsSpaceInfo[thId].totTS.minX, thEndX = threadsSpaceInfo[thId].totTS.maxX;
        int thBeginY = threadsSpaceInfo[thId].totTS.minY, thEndY = threadsSpaceInfo[thId].totTS.maxY;

        fprintf(f, "%d-%d \n", thXdim, thYdim);

        for (int y = thBeginY; y < thEndY; y++) {
            for (int x = thBeginX; x <  thEndX; x++) {	
                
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
T &Space2DPthreadsSmart<T>::getCell(int x, int y)
{
    x = getToroidal(x, this->dimX);
    y = getToroidal(y, this->dimY);

    // debug togliere controllo per incrementare velocità
    if(x < 0 || y < 0 || x > dimX || y > dimY)
        printf("coordinate fuori!!!! tentato su --> [%d,%d] max --> [%d,%d]", x, y, dimX, dimY);

    return matrixCurr[i(x, y)];
}

template <typename T>
void Space2DPthreadsSmart<T> :: setCell(unsigned x, unsigned y, const T &value){
    matrixNext[i(x, y)] = value;
}

template <typename T>
void Space2DPthreadsSmart<T> :: initCell(unsigned x, unsigned y, const T &value){
    
    // debug togliere controllo per incrementare velocità
    if(x < 0 || y < 0 || x > dimX || y > dimY)
        printf("coordinate fuori!!!! tentato su --> [%d,%d] max --> [%d,%d]", x, y, dimX, dimY);
    
    matrixCurr[i(x, y)] = value;
    matrixNext[i(x, y)] = value;
}

template <typename T>
RangeCoord Space2DPthreadsSmart<T>::getDimension(){
    RangeCoord range;
    range.minX = 0;
    range.minY = 0;

    range.maxX = dimX;
    range.maxY = dimY;
    return range;
}

template <class T>
ThreadSpaceInfo Space2DPthreadsSmart<T>::getThreadSpaceInfo(int thId)
{
    return threadsSpaceInfo[thId];
}

template <class T>
void Space2DPthreadsSmart<T>::calculateThreadsRange()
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
        threadsSpaceInfo[thId].totTS.minX = offsetX;
        threadsSpaceInfo[thId].totTS.minY = offsetY;
        threadsSpaceInfo[thId].totTS.maxX = offsetX + threadDimX;
        threadsSpaceInfo[thId].totTS.maxY = offsetY + threadDimY;

        if(borderSizeX == 0 && borderSizeY == 0)
        {
            printf("\n\nbordo 0\n\n");

            threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::N].minX = offsetX;
            threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::N].minY = offsetY;
            threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::N].maxX = offsetX + threadDimX;
            threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::N].maxY = offsetY + threadDimY;
            continue;
        }

        // impostiamo il range della zona interna che può essere elaborata senza attendere
        // alcun thread
        threadsSpaceInfo[thId].innerTS.minX = threadsSpaceInfo[thId].totTS.minX + borderSizeX;
        threadsSpaceInfo[thId].innerTS.maxX = threadsSpaceInfo[thId].totTS.maxX - borderSizeX;
        threadsSpaceInfo[thId].innerTS.minY = threadsSpaceInfo[thId].totTS.minY + borderSizeY;
        threadsSpaceInfo[thId].innerTS.maxY = threadsSpaceInfo[thId].totTS.maxY - borderSizeY;

        // impostiamo il range del bordo N
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::N].minX = threadsSpaceInfo[thId].totTS.minX;
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::N].maxX = threadsSpaceInfo[thId].totTS.maxX;
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::N].minY = threadsSpaceInfo[thId].totTS.minY;
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::N].maxY = threadsSpaceInfo[thId].totTS.minY + borderSizeY;

        // impostiamo il range del bordo S
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::S].minX = threadsSpaceInfo[thId].totTS.minX;
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::S].maxX = threadsSpaceInfo[thId].totTS.maxX;
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::S].minY = threadsSpaceInfo[thId].totTS.maxY - borderSizeY;
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::S].maxY = threadsSpaceInfo[thId].totTS.maxY;

        // impostiamo il range del bordo E
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::E].minX = threadsSpaceInfo[thId].totTS.maxX - borderSizeY;
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::E].maxX = threadsSpaceInfo[thId].totTS.maxX;
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::E].minY = threadsSpaceInfo[thId].totTS.minY + borderSizeY;
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::E].maxY = threadsSpaceInfo[thId].totTS.maxY - borderSizeY;

        // impostiamo il range del bordo W
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::W].minX = threadsSpaceInfo[thId].totTS.minX;
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::W].maxX = threadsSpaceInfo[thId].totTS.minX + borderSizeX;
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::W].minY = threadsSpaceInfo[thId].totTS.minY + borderSizeY;
        threadsSpaceInfo[thId].borders[ThreadSpaceInfo::Borders::W].maxY = threadsSpaceInfo[thId].totTS.maxY - borderSizeY;

    }
    
}

template <class T>
void Space2DPthreadsSmart<T>::startStep(int step)
{
    if(step == nSteps-1)
      stampa(step);
#ifndef NOOUTPUT
    if(this->visualize())
    	stampa(step);
#endif
}

template <class T>
unsigned Space2DPthreadsSmart<T>::getStepCorrente()
{
    return actualStep;
}

template <class T>
void Space2DPthreadsSmart<T>::setActualStep(unsigned step)
{
    actualStep = step;
}