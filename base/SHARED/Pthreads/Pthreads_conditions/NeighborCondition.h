#ifndef NEIGHBORCONDITION_H
#define NEIGHBORCONDITION_H

#include <pthread.h>
#include <iostream>

// bisogna cambiare le firme?
#define ind(x, y) ((y)*(this->xRegionsN) + (x))//|< macro for converting 2D coordinates in the index of the space array
#define getTor(index, size) ((index)<0?((size)+(index)):( (index)>((size)-1)?((index)-(size)):(index) ) )

class NeighborCondition
{
public:
    enum Direction
    {
        N,
        NE,
        E,
        SE,
        S,
        SW,
        W,
        NW,
        last
    };

    NeighborCondition(unsigned xRegionsN, unsigned yRegionsN);
    ~NeighborCondition();
    virtual void checkNearTikets(unsigned me);

    virtual void takeNextTiket(unsigned me);
    // debug function
    void checkDirection(int me){
        if(me > regionsNTot)
            std::cout << "questo thread non esiste";

        for (int i = 0; i < 8; i++)
        {
            if(threadsNeighbourhood[me][i] == -1)
                continue;

            std::cout << " vicino " << threadsNeighbourhood[me][i] << "\n";
        }
        
    }

protected:
    unsigned xRegionsN;
    unsigned yRegionsN;
    unsigned regionsNTot;

    int **threadsNeighbourhood;
    pthread_cond_t *waitNeighbors;
    /**
     * @brief the "tiket" of all the thread, a "tiket" say at wich step a thread
     * is arrived at this point
    */
    unsigned *neighborsTikets;

    /**
     * @param me my id
     * @param neighborDirection the direction where we want know the neighbor id
     *   
     * @return the id of the neighbor
     */
    unsigned getNeighborId(unsigned myId, Direction neighborDirection);
    
    /**
     * @brief used to know if a thread has to wait his neighbors, if the "tiket" of
     * a thrad is "bigger" than the neighbors one he will wait
    */
    bool haveToWait(int me);

private:
    pthread_mutex_t mutex;

    /**
     * used to calc the possible direction where to find a neighbor, if the structure
     * is one dimentional in a way some of the direction are useles
    */
    void calcThreadsNeighbourhood();
};

#endif