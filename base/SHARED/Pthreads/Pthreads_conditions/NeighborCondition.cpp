#include "NeighborCondition.h"

NeighborCondition::NeighborCondition(unsigned xRegionsN, unsigned yRegionsN)
{
    this->xRegionsN = xRegionsN;
    this->yRegionsN = yRegionsN;
    this->regionsNTot = xRegionsN*yRegionsN;
    
    neighborsTikets = new unsigned[regionsNTot];
    for(unsigned i = 0; i < regionsNTot; ++i)
        neighborsTikets[i] = 0;

    // inizializzazione del mutex
    pthread_mutex_init(&mutex, nullptr);

    // inizializzazione delle conditions
    waitNeighbors = new pthread_cond_t[regionsNTot];
    for(unsigned i = 0; i < regionsNTot; ++i)
        pthread_cond_init(&waitNeighbors[i], nullptr);

    // creazione degli array dei vicini per ogni thread
    threadsNeighbourhood = new int*[regionsNTot];
    for (int thId = 0; thId < regionsNTot; thId++)
        threadsNeighbourhood[thId] = new int[8];
    calcThreadsNeighbourhood();
}

NeighborCondition::~NeighborCondition()
{
    pthread_mutex_destroy(&mutex);

    for(unsigned i = 0; i < regionsNTot; ++i)
        pthread_cond_destroy(&waitNeighbors[i]);

    delete [] waitNeighbors;
    delete [] neighborsTikets;
}


// ----> x
// |      
// |      
// v y    
// ╔═══╦═══╦═══╗
// ║ NW║ N ║ NE║
// ╠═══╬═══╬═══╣
// ║ W ║   ║ E ║
// ╠═══╬═══╬═══╣
// ║ SW║ S ║ SE║
// ╚═══╩═══╩═══╝

// controllare direttamente nell'array del thread
unsigned NeighborCondition::getNeighborId(unsigned myId, Direction neighborDirection)
{
    int x = myId%xRegionsN, y = myId/xRegionsN; 
    unsigned neighborX, neighborY;

    switch (neighborDirection)
    {
    case NW:
        neighborX = getTor(x-1, xRegionsN);
        neighborY = getTor(y-1, yRegionsN);
        break;
    case N:
        neighborX = x;
        neighborY = getTor(y-1, yRegionsN);
        break;
    case NE:
        neighborX = getTor(x+1, xRegionsN);
        neighborY = getTor(y-1, yRegionsN);
        break;
    case W:
        neighborX = getTor(x-1, xRegionsN);
        neighborY = getTor(y, yRegionsN);
        break;
    case E:
        neighborX = getTor(x+1, xRegionsN);
        neighborY = getTor(y, yRegionsN);
        break;
    case SW:
        neighborX = getTor(x-1, xRegionsN);
        neighborY = getTor(y+1, yRegionsN);
        break;
    case S:
        neighborX = x;
        neighborY = getTor(y+1, yRegionsN);
        break;
    case SE:
        neighborX = getTor(x+1, xRegionsN);
        neighborY = getTor(y+1, yRegionsN);
        break;
    }
    
    return ind(neighborX, neighborY);
}

bool NeighborCondition::haveToWait(int me)
{
    for (int dir = 0; dir < 8; dir++)
    {
        int neighborId = threadsNeighbourhood[me][dir];
        if(neighborId != -1 && neighborsTikets[me] > neighborsTikets[neighborId])
            return true;
    }

    return false;
}

void NeighborCondition::calcThreadsNeighbourhood()
{
    for (int thId = 0; thId < regionsNTot; thId++)
    {
        for (int dir = 0; dir < 8; dir++)
        {
            threadsNeighbourhood[thId][dir] = -1;
        }
        
        if(xRegionsN != 1 && yRegionsN != 1)
        {
            threadsNeighbourhood[thId][NW] = getNeighborId(thId, NW);
            threadsNeighbourhood[thId][NE] = getNeighborId(thId, NE);
            threadsNeighbourhood[thId][SE] = getNeighborId(thId, SE);
            threadsNeighbourhood[thId][SW] = getNeighborId(thId, SW);
        }

        if(xRegionsN != 1){
            threadsNeighbourhood[thId][W] = getNeighborId(thId, W);
            threadsNeighbourhood[thId][E] = getNeighborId(thId, E);
        }

        if(yRegionsN != 1){
            threadsNeighbourhood[thId][N] = getNeighborId(thId, N);
            threadsNeighbourhood[thId][S] = getNeighborId(thId, S);
        }
    }
}

void NeighborCondition::checkNearTikets(unsigned me)
{
    pthread_mutex_lock(&mutex);

    while(haveToWait(me))
        pthread_cond_wait(&waitNeighbors[me], &mutex);

    pthread_mutex_unlock(&mutex);
}

void NeighborCondition::takeNextTiket(unsigned me)
{
    pthread_mutex_lock(&mutex);

    neighborsTikets[me]++;

    for (int dir = 0; dir < 8; dir++)
    {
        int neighborId = threadsNeighbourhood[me][dir];
        if(neighborId == -1)
            continue;

        pthread_cond_signal(&waitNeighbors[neighborId]);
    }

    pthread_mutex_unlock(&mutex);
}
