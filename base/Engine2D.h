#ifndef ENGINE_H
#define ENGINE_H

#include "Model2D.h"
#include "Space2D.h"
#include "Config.h"


/*!
Base class for a the engine that executes a 2D cellular automata
*/
template <class T, class S, class M>
class Engine2D{
    public:
    Space2D<T,S>  * space;//!<  the CA space
    Model2D<T,S,M>* model;//!<  the application model
    int nsteps;//!<  the number of steps
    char * executionContext;

    Engine2D(Config * config, char* contextExecution);
    
    /**
     * @brief loadBalanceSteps
     * 
     * The number of steps after we do the load balance
     */
    int loadBalanceSteps;
  
    

    /*! \brief sets the space

    This function must be called during the setup phase in order to give acquaintance of the space to the engine 
    
      \param space the CA space
    */
    void setSpace(Space2D<T,S> *space)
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
    
    /*! \brief starts the execution of the engine
    
      the execution of the engine corresponds to: (i) call the model \link Model2D<T>::init init \endlink function for CA space initialization; (ii) execute the control 
      loop for \link nsteps nsteps \endlink steps. At each step, the \link Space2D<T>::startStep startStep \endlink function of the space object is called. Afterwards,
      the transition function (\link Model2D<T>::transitionFunction transitionFunction \endlink) is called on all the cells returned by the
      \link Space2D<T>::getRange getRange \endlink function of the space object, finally, the read and write matrices are swapped by calling the 
      Space2D<T>::swap swap \endlink function of the space object. (iii) call the function (\link Model2D<T>::finalize finalize \endlink) of the model object for 
      possible final operations.   
    */
    void start();

  /**
   * @brief Set the Load Balance Steps Function
   * 
   * Set after what number of steps
   * we could do load balance
   * 
   * @param loadBalanceSteps number
   */
  void setLoadBalanceSteps(int loadBalanceSteps){
    this->loadBalanceSteps = loadBalanceSteps;
  }

};

#endif
