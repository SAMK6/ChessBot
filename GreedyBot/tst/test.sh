#!/usr/bin/env bash

depth="${2:-}"

case "$1" in
  -sandbox)
	  gcc -o test main.c ../src/core/MoveGenerator.c ../src/core/BitBoard.c ../src/core/Translator.c ../src/core/Magics.c ../src/core/Search.c ../src/core/Evaluate.c ../src/generators/BitMasks.c
    
    ./test
    
    rm test
    ;;
  -speed)
    gcc -O3 -march=native -flto -o perft perft.c ../src/core/MoveGenerator.c ../src/core/BitBoard.c ../src/core/Translator.c ../src/core/Magics.c
	  gcc -O3 -march=native -flto -o PerftTest PerftTest.c ../src/core/MoveGenerator.c ../src/core/BitBoard.c ../src/core/Translator.c ../src/core/Magics.c
	  gcc -O3 -march=native -flto -o SearchTest SearchTests.c ../src/core/MoveGenerator.c ../src/core/BitBoard.c ../src/core/Translator.c ../src/core/Magics.c ../src/core/Search.c ../src/core/Evaluate.c

    time ./perft ${depth:+"$depth"}
    time ./PerftTest
    time ./SearchTest

    rm perft PerftTest SearchTest
    ;;
  *)
    gcc -o BitBoardTest BitBoardTest.c ../src/core/BitBoard.c ../src/core/Magics.c
	  gcc -o TranslatorTest TranslatorTest.c ../src/core/BitBoard.c ../src/core/Translator.c ../src/core/Magics.c ../src/core/MoveGenerator.c
	  gcc -o BitMaskTest BitMaskTests.c ../src/generators/BitMasks.c ../src/core/Magics.c
	  gcc -o MoveGeneratorTest MoveGeneratorTests.c ../src/core/MoveGenerator.c ../src/core/BitBoard.c ../src/core/Translator.c ../src/core/Magics.c
	  gcc -o MagicTests MagicTests.c ../src/core/BitBoard.c ../src/generators/BitMasks.c ../src/core/Translator.c ../src/core/Magics.c

    ./BitBoardTest
    ./TranslatorTest
    ./BitMaskTest
    ./MoveGeneratorTest
    ./MagicTests

    rm BitBoardTest TranslatorTest BitMaskTest MoveGeneratorTest MagicTests
    ;;
esac