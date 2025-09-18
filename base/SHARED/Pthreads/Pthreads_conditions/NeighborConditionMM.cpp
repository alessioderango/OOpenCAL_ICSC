#include "NeighborConditionMM.h"

NeighborConditionMM::NeighborConditionMM(unsigned xRegionsN, unsigned yRegionsN)
    :NeighborCondition(xRegionsN, yRegionsN)
{
    regionsMutex = new pthread_mutex_t[this->regionsNTot];

    for(int i = 0; i < this->regionsNTot; ++i)
        pthread_mutex_init(&regionsMutex[i], nullptr);
}

NeighborConditionMM::~NeighborConditionMM()
{
    for(int i = 0; i < this->regionsNTot; ++i)
        pthread_mutex_destroy(&regionsMutex[i]);

    delete[] regionsMutex;
}

void NeighborConditionMM::checkNearTikets(unsigned me)
{
    // se esiste una sola regione non c'è bisogno di controllare 
    // i tiket dei vicini
    if(xRegionsN == 1 && yRegionsN == 1)
        return;

    for (int dir = 0; dir < 8; dir++){
        int neighborId = threadsNeighbourhood[me][dir];
        if(neighborId == -1)
            continue;

        pthread_mutex_lock(&regionsMutex[neighborId]);

        while(neighborsTikets[me] > neighborsTikets[neighborId])
            pthread_cond_wait(&waitNeighbors[me], &regionsMutex[neighborId]);

        pthread_mutex_unlock(&regionsMutex[neighborId]);
    }

    // // se esiste una sola regione non c'è bisogno di controllare 
    // // i tiket dei vicini
    // if(xRegionsN == 1 && yRegionsN == 1)
    //     return;

    // // quindi di base viene impostato a N il mutex che andrà nella condition
    // // - se la matrice è unidimensionale su X il mutex della condition sarà E
    // // - se la matrice è unidimensionale su Y il mutex della condition sarà N
    // int condMutex = N;
    // if(yRegionsN == 1)
    //     condMutex = E;

    // // effettuiamo un'operazione di lock su tutte le condition disponibili
    // for (int dir = 0; dir < 8; dir++){
    //     int neighborId = threadsNeighbourhood[me][dir];
    //     if(neighborId == -1)
    //         continue;

    //     printf("sono %d lock su %d\n", me, neighborId);
    //     pthread_mutex_lock(&regionsMutex[neighborId]);
    //     printf("sono %d preso lock su %d\n", me, neighborId);
    // }

    // while(haveToWait(me)){
    //     for (int dir = 0; dir < 8; dir++){
    //         int neighborId = threadsNeighbourhood[me][dir];
    //         if(neighborId == -1 || dir == condMutex)
    //             continue;

    //         pthread_mutex_unlock(&regionsMutex[neighborId]);
    //     }

    //     pthread_cond_wait(&waitNeighbors[me], &regionsMutex[condMutex]);

    //     for (int dir = 0; dir < 8; dir++){
    //         int neighborId = threadsNeighbourhood[me][dir];
    //         if(neighborId == -1 || dir == condMutex)
    //             continue;

    //         pthread_mutex_lock(&regionsMutex[neighborId]);
    //     }
    // }
    
    // // effettuiamo un'operazione di unlock su tutte le condition disponibili
    // for (int dir = 0; dir < 8; dir++){
    //     int neighborId = threadsNeighbourhood[me][dir];
    //     if(neighborId == -1)
    //         continue;

    //     pthread_mutex_unlock(&regionsMutex[neighborId]);
    // }
}

void NeighborConditionMM::takeNextTiket(unsigned me)
{
    pthread_mutex_lock(&regionsMutex[me]);

    neighborsTikets[me]++;

    for (int dir = 0; dir < 8; dir++)
    {
        int neighborId = threadsNeighbourhood[me][dir];
        if(neighborId == -1)
            continue;

        pthread_cond_signal(&waitNeighbors[neighborId]);
    }

    pthread_mutex_unlock(&regionsMutex[me]);
}
