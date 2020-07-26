#!/bin/bash

gcc -std=gnu89 -Wall -Wextra -fpic -o sorter src/sorter.c 
time ./sorter
rm sorter
echo ""
echo "ls /home/user1/temp/optichiver"
ls /home/user1/temp/optichiver
echo ""
echo "tree /home/user1/temp/optichiver/output"
tree /home/user1/temp/optichiver/output
echo ""
echo "rm -r /home/user1/temp/optichiver/output"
rm -r /home/user1/temp/optichiver/output*

