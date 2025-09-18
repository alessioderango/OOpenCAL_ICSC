all: ball sciddicaT heterogeneous

liballegro=-L./libraries/allegro/lib -lalleg
incallegro=-I./libraries/allegro/include
LIBRARIES=LD_LIBRARY_PATH=./libraries/allegro/lib

ball:
	g++ mainGenerator.cpp -o mainGenerator && ./mainGenerator ../models/Ball/BallCell.h BallCell
	g++ -std=c++11 main.cpp -g -O0 ../models/Ball/BallCell.h ../base/Element.h $(incallegro) $(liballegro) -o visualizer_ball
	rm mainGenerator

sciddicaT:
	g++ mainGenerator.cpp -o mainGenerator && ./mainGenerator ../models/SciddicaT/SciddicaTCell.h SciddicaTCell
	g++ -std=c++11 main.cpp -g -O0 ../models/SciddicaT/SciddicaTCell.h -I../base $(incallegro) $(liballegro) -o visualizer_sciddicaT
	rm mainGenerator

heterogeneous:
	g++ mainGenerator.cpp -o mainGenerator && ./mainGenerator ../models/Heterogeneous2D/Parameter.h Parameter
	g++ -std=c++11 main.cpp -g -O0 ../models/Heterogeneous2D/Parameter.h ../base/Element.h $(incallegro) $(liballegro) -o visualizer_heterogeneous
	rm mainGenerator

run_visualizer_sciddicaT_cuda:
	$(LIBRARIES) ./visualizer_sciddicaT ../models/SciddicaTCUDA/Configuration.txt 2
run_visualizer_ball:
	$(LIBRARIES) ./visualizer_ball ../models/Ball/Configuration_old.txt 2
run_visualizer_sciddicaT:
	$(LIBRARIES) ./visualizer_sciddicaT ../models/SciddicaT/Configuration.txt 1
run_visualizer_heterogeneous:
	$(LIBRARIES) ./visualizer_heterogeneous ../models/Heterogeneous2D/Configuration.txt 4
run_visualizer_heterogeneous_cuda:
	$(LIBRARIES) ./visualizer_heterogeneous ../models/Heterogeneous2DCUDA/Configuration.txt 4


clean:
	rm -rf visualizer_*
	rm -rf mainGenerator


