RUNS = 100
MEM_RUNS = 10

all: measure_perlin measure_value_trilinear measure_value_tricubic measure_worley memprofile_perlin memprofile_value_trilinear memprofile_value_tricubic memprofile_worley opengl_driver

run_render: opengl_driver
	./bin/opengl_driver clouds.vert clouds.frag 20

run: opengl_driver
	./bin/opengl_driver clouds.vert clouds.frag -1

run_measuretime: all 
	/usr/bin/time -v bin/measure_perlin $(RUNS)
	/usr/bin/time -v bin/measure_value_trilinear $(RUNS)
	/usr/bin/time -v bin/measure_value_tricubic $(RUNS)
	/usr/bin/time -v bin/measure_worley $(RUNS)

run_memprofile: all
	valgrind --tool=massif --stacks=yes --massif-out-file=memprofile_results/memprofile_perlin.massif --max-snapshots=20 --detailed-freq=1 ./bin/memprofile_perlin $(MEM_RUNS)
	valgrind --tool=massif --stacks=yes --massif-out-file=memprofile_results/memprofile_value_trilinear.massif  --max-snapshots=20 --detailed-freq=1 ./bin/memprofile_value_trilinear $(MEM_RUNS)
	valgrind --tool=massif --stacks=yes --massif-out-file=memprofile_results/memprofile_value_tricubic.massif --max-snapshots=20 --detailed-freq=1 ./bin/memprofile_value_tricubic $(MEM_RUNS)
	valgrind --tool=massif --stacks=yes --massif-out-file=memprofile_results/memprofile_worley.massif --max-snapshots=20 --detailed-freq=1 ./bin/memprofile_worley $(MEM_RUNS)

measure_worley: bin_dir
	gcc -g -Wall -o bin/measure_worley measure_worley.c noiselib.c -lm

measure_value_tricubic: bin_dir
	gcc -g -Wall -o bin/measure_value_tricubic measure_value_tricubic.c noiselib.c -lm

measure_value_trilinear: bin_dir
	gcc -g -Wall -o bin/measure_value_trilinear measure_value_trilinear.c noiselib.c -lm

measure_perlin: bin_dir
	gcc -g -Wall -o bin/measure_perlin measure_perlin.c noiselib.c -lm

memprofile_worley: bin_dir
	gcc -g -Wall -o bin/memprofile_worley memprofile_worley.c noiselib.c -lm

memprofile_value_tricubic: bin_dir
	gcc -g -Wall -o bin/memprofile_value_tricubic memprofile_value_tricubic.c noiselib.c -lm

memprofile_value_trilinear: bin_dir
	gcc -g -Wall -o bin/memprofile_value_trilinear memprofile_value_trilinear.c noiselib.c -lm

memprofile_perlin: bin_dir
	gcc -g -Wall -o bin/memprofile_perlin memprofile_perlin.c noiselib.c -lm

opengl_driver: bin_dir
	gcc -g -Wall -o bin/opengl_driver opengl_driver.c noiselib.c -lglfw -lGL -lGLEW -lm

bin_dir:
	rm -rf ./bin
	mkdir -p bin
