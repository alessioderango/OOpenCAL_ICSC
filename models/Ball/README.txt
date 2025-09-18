#Ball
The Ball Cellular Automata simulated a 2d Ball over the domain

#Configuration file Configuration.txt

number_of_columns: 160    
number_of_rows: 130
border_size_x: 1
border_size_y: 1
number_borders: 2 
number_node_x: 3
number_node_y: 3
number_steps: 200
output_file_name: ballout
 
#Targets Makefile

make clean

make nolb
make lb1
make lb2
make lb3

make run_lb1
make run_lb2
make run_lb3
make run_nolb

make all

the executable takes as input the following parameters by argv:

#1 stepLB:     the step where the LB takes place
#2 sleepVive:  the workload referred to alive cells (by default the black one)
#3 sleepMorte: the workload referred to dead cells  (by default the red one) 
#4 nNodeX:     the number of node over the X dimension
#5 nNodeY      the number of node over the Y dimension

By default the run targets use the following parameter:
mpirun -np 16 ./ball_lb1 100 1000 1 4 4

tepLB:     100
sleepVive:  1000
sleepMorte: 1 
nNodeX:     4
nNodeY:     4


when the nolb run target the stepLB is not necessary:
mpirun -np 16 ./bal_nolb 1000 1 4 4 

sleepVive:  1000
sleepMorte: 1 
nNodeX:     4
nNodeY:     4


If the last two values are not specify by argv the number_node_y and number_node_y will considered


#LB3
rm -rf Output/* && reset && make lb3 && mpirun --oversubscribe -np 16 ./BallTest 1 5 1000 1 4 4

#NOLB
rm -rf Output/* && reset && make nolb && mpirun --oversubscribe -np 16 ./BallTest 1 30 100 1 16 1
