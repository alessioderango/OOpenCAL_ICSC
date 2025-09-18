#ifndef NEIGHBORCONDITIONMM_H 
#define NEIGHBORCONDITIONMM_H

#include "NeighborCondition.h"

class NeighborConditionMM : public NeighborCondition
{
private:
    pthread_mutex_t *regionsMutex;

public:
    NeighborConditionMM(unsigned xRegionsN, unsigned yRegionsN);
    ~NeighborConditionMM();

    void checkNearTikets(unsigned me) override;

    void takeNextTiket(unsigned me) override;
};

#endif