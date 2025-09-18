**OOpenCAL** is a platform for transparent and efficient parallel execution of cellular automata models. The
architecture of OOpenCAL, leveraging the object-oriented paradigm of C++, ensures completely transparent
parallel execution and a strong “separation of concerns” between issues related to parallel execution and
the model implementation. OOpenCAL allows the modeler to be entirely unaware of the parallel execution
context, ensuring that the code implementing the cellular automata model remains the same regardless of
whether the parallel execution is based on a shared-memory, distributed-memory or GPU-based context,
and regardless of the specific parallel execution optimization adopted.

**Cellular automata** (CA) are powerful and versatile tools for assessing environmental risks thanks to their
ability to model complex systems with spatial and temporal dynamics. They make it possible to simulate
the spread of pollutants, wildfires, soil erosion, and other environmental processes on discrete spatial grids,
leveraging the computational efficiency of parallel computing. As the spatial extent and computational
complexity required by a specific physical phenomenon increase, the adoption of high-performance
computing techniques and resources becomes progressively more necessary. In particular, due to their
local and independent rules, simulations of complex systems based on cellular automata modeling can be
efficiently implemented on parallel machines. To this end, low-level implementations of CA execution must
be designed for each parallel execution context, such as shared-memory architectures, distributed-memory
architectures, and modern GPU-based systems. Furthermore, although parallel computing has undoubtedly
proven effective in many application scenarios, overhead may arise from the parallelization process itself,
potentially reducing the achievable benefits. To reduce this overhead, several strategies (e.g., load
balancing) have been devised.
