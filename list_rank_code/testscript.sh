#!/bin/bash

mini=10
maxi=27

proglist=("listrank" "naiverank")

preprocessingdone=0

mypid=$$


next_stage(){
    echo "got signal"
    ((preprocessingdone++))
}

trap next_stage SIGUSR1



for prog in ${proglist[@]}; do
    for ((i=mini ; i<=maxi ; i++)); do
        for ((rand=1 ; rand<=10 ; k++)); do
            for ((k=1 ; k<=16 ; k=k*2)); do
                preprocessingdone=0
                taskset -c 0 ./$prog $i $rand $k $mypid &
                prog_pid=$!

                while (( $preprocessingdone<1 )); do
                    sleep 1;
                done

                echo "Should be running perf now...."
                kill -s SIGUSR1 $prog_pid

                echo "Test starst: $i $k $rand" >> "data$prog.txt"
                sudo perf stat -d -p $prog_pid 2>> "data$prog.txt"
            done
        done
    done
done




