#!/bin/sh

#HOW TO RUN
# -c  (--context)    context execution
# -m  (--model)      model
# -s  (--cell_state) cell state
# opencal_compile.sh -c=ALL -m=Ball -s=BallCell

# Leggi Parametri
# Genera main in base al contesto
# Compila

#parser input args
while getopts c:m:s:f: flag
do
    case "${flag}" in
        c) context=${OPTARG};;
        m) model=${OPTARG};;
        s) cell_state=${OPTARG};;
        f) compile_flag=${OPTARG};;
    esac
done

echo $context
echo $model
echo $cell_state
echo $compile_flag

oopencal_home=$(echo $OOPENCAL_HOME)/base
echo $oopencal_home
output=$(cat $oopencal_home/executionContexts.txt | grep $context)
stringarray=($output)
executionContext=${stringarray[0]}
extention=${stringarray[1]}
compileTarget=${stringarray[2]}
runTarget=${stringarray[3]}
echo "executionContext " $executionContext
echo "extentions " $extentions
echo "compileTarget " $compileTarget
echo "runTarget " $runTarget

$(printf "#include \"%s.h\" \n#include \"../../base/main.cpp\" \nint main(int argc, char* argv[]) {\n\t"%s"("%s","%s", argv[1]);\n}" ${model} ${executionContext} ${model} ${cell_state} > main.${extention})


if [ $context == "ALL" ]; then
    echo "ALL"
    while IFS= read -r line
    do
    #stringarray=($line)
    stringarray=($line)
    executionContext=${stringarray[0]}
    extention=${stringarray[1]}
    compileTarget=${stringarray[2]}
    runTarget=${stringarray[3]}
    echo "$line"
    echo "executionContext $executionContext"

    $(printf "#include \"%s.h\" \n#include \"../../base/main.cpp\" \nint main(int argc, char* argv[]) {\n\t"%s"("%s","%s", argv[1]);\n}" ${model} ${executionContext} ${model} ${cell_state} > main.${extention})

    if [ $executionContext != "ExecutionContexts" ]; then
        make -C ../../base model_path=$(pwd) $compileTarget $compile_flag executionContext=${executionContext}
    fi
    
    done < "$oopencal_home/executionContexts.txt"
else
    make -C ../../base model_path=$(pwd) $compileTarget $compile_flag executionContext=${executionContext}
fi  
