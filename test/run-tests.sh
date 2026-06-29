#!/bin/bash

if [ -f ./build/gtests ]; then
    ./build/gtests 2> /dev/null
else
    echo -e "GTests not available. Perhaps you forgot to compile them? (binary loc: ./build/gtests)"
fi 