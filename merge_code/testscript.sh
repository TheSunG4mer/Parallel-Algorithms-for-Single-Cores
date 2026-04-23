#!/bin/bash

i=1

mini=10
maxi=28

proglist=("norM" "norM-hl" "multiM" "multiM-hl" "dualM" "dualM-hl" "predM" "predM-hl")

preprocessingdone=0

mypid=$$


next_stage(){
    echo "got signal"
    ((preprocessingdone++))
}

trap next_stage SIGUSR1



for prog in ${proglist[@]}; do
    for ((i=mini ; i<=maxi ; i++)); do
        maxk=1
        if [[ $prog == multi* ]]; then
            maxk=8
        fi
        for ((k=1; k<=maxk ; k++)); do
            for ((rand=1 ; rand<11 ; rand++)); do 
                preprocessingdone=0
                ./$prog $i $rand $k $mypid &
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




