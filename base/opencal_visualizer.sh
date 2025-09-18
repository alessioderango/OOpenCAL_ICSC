#!/bin/sh

#HOW TO RUN
# -c  (--context)    context execution
# -d  (--context)    configuration file

#parser input args
while getopts c:d: flag
do
    case "${flag}" in
        c) classname=${OPTARG};;
        d) configuration_file=${OPTARG};;
    esac
done

visualizer_home=$(echo $OOPENCAL_VISUALIZER_HOME)
generator_filename="mainProxyVisualizerGenerator.cpp"
generator_path=${visualizer_home}/mainProxyVisualizerGenerator/

path_=$(pwd)

$(cd $generator_path && g++ $generator_filename -o generator && ./generator $path_/${classname} $classname && cp SceneWidgetVisualizerProxy.h $visualizer_home)

$(cd $visualizer_home && cmake . && make && ./QtVtkViewer $path_/$configuration_file 1)