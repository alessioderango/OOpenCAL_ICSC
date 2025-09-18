#!/bin/sh

#HOW TO RUN
# -c  (--context)    context execution
# -d  (--context)    configuration file

#parser input args
while getopts c:d: flag
do
    case "${flag}" in
        c) context=${OPTARG};;
        d) configuration_file=${OPTARG};;
    esac
done

oopencal_home=$(echo $OOPENCAL_HOME)/base
echo $oopencal_home
output=$(cat $oopencal_home/executionContexts.txt | grep $context)
stringarray=($output)
executionContext=${stringarray[0]}
extention=${stringarray[1]}
compileTarget=${stringarray[2]}
runTarget=${stringarray[3]}
nx=$(cat ${configuration_file} | grep number_node_x | sed -e 's/number_node_x=//')
ny=$(cat ${configuration_file} | grep number_node_y | sed -e 's/number_node_y=//')
np=$(echo "${nx}*${ny}" | bc)
if [ $context == "CUDA2D" ]; then
    np=1
fi
echo $np
make -C ../../base model_path=$(pwd) $runTarget executionContext=$executionContext configuration_file=$(pwd)/$configuration_file np=${np}
