#ifndef ENGINELB_H
#define ENGINELB_H


#include "Space2DMpiLB.h"
#include "../../Model2D.h"


/*!
Base class for a the engine that executes a 2D cellular automata
*/
template <class T, class S, class M>
class Engine2DMPILB {

private:
    long long currTimestamp();
protected:
    Space2D<T,S>  * space;//!<  the CA space
    Model2D<T,S,M>* model;//!<  the application model
    int nsteps;//!<  the number of steps
    long lastTime = 0;
    int firstLB =1; //!< the first step to run Load balancing
    int stepLB; //!< the number of steps between to consecutive loab balancing steps
    int loadWindowStepTime = 1; //!< number of the steps to be considered to estimate LB 
    char* executionContext;
public:

    Engine2DMPILB(Config * config, char* executionContext);

    /*! \brief sets the space

    This function must be called during the setup phase in order to give acquaintance of the space to the engine 
    
      \param space the CA space
    */
    void setSpace(Space2DMpiLB<T> *space)
    {
        this->space = space;
    }

    /*! \brief sets the application model
    
      This function must be called during the setup phase in order to give acquaintance of the application model to the engine 
    
      \param model the application model
    */
    void setModel(Model2D<T,S,M> *model)
    {
        this->model = model;
    }

    /*! \brief sets the number of steps
    
      \param nsteps the number of steps
    */
    void setNsteps(int nsteps){
        this->nsteps = nsteps;
    }

    void setStepLB(int stepLB){
        this->stepLB = stepLB;
    }
    void setFirstLB(int firstLB){
        this->firstLB = firstLB;
    }
    void setLoadWindowStepTime(int loadWindowStepTime){
        this->loadWindowStepTime = loadWindowStepTime;
    }

    
    
    /*! \brief starts the execution of the engine
    
      the execution of the engine corresponds to: (i) call the model \link Model2D<T>::init init \endlink function for CA space initialization; (ii) execute the control 
      loop for \link nsteps nsteps \endlink steps. At each step, the \link Space2D<T>::startStep startStep \endlink function of the space object is called. Afterwards,
      the transition function (\link Model2D<T>::transitionFunction transitionFunction \endlink) is called on all the cells returned by the
      \link Space2D<T>::getRange getRange \endlink function of the space object, finally, the read and write matrices are swapped by calling the 
      Space2D<T>::swap swap \endlink function of the space object. (iii) call the function (\link Model2D<T>::finalize finalize \endlink) of the model object for 
      possible final operations.   
    */
    void start();

};

#endif
