#!/bin/sh

command=$1
command2=$2

echo "test $(pwd)"

make -C ../../base model_path=$(pwd) $command $command2