#!/bin/sh
mkdir -p build
pushd build
if [ "$1" == "debug" ]; then
    g++ ../cpp/strings_basics.cpp -I../cpp -std=c++23 -Werror -Wall -o strings-basics -g
else
    g++ ../cpp/strings_basics.cpp -I../cpp -std=c++23 -Werror -Wall -o strings-basics
fi
popd