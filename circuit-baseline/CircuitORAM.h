#pragma once
#include "Eviction.h"
#include "Tree.h"
#include "Stash.h"
#include "PositionMap.h"
#include <vector> //you might need this when you write it, it's like a List into which you can put things in random order => flexible array growing in size
using namespace std;

struct CircuitORAM {
    int N; //number of data blocks => number of rows in table
    int L; //num of levels
    int Z; //num of slots in buckets (= in nodes of the tree)
    int stashSize; 
    int step;
    Tree tree;
    Stash stash;
    PositionMap map;

    static CircuitORAM createCircORAM() {
       //set up
    }

 
    int revealLeaf() {
        //reveal the computed number
    }

    Block readAndRemove() {
        //paper's read & remove
    }

    //deterministic eviction like suggested in paper (there's an alg for that + also random, i only chose deterministic atm, we can do the other one too)
    //i started implementing the pseudocode but didn't finish - you can do it or txt me if you don't have time
    void evict() {
       int numLeaves = 1 << (L - 1);
       int leaf0 = bitrev((2*step) % numLeaves, L - 1);
       int leaf1 = bitrev((2*step + 1) % numLeaves, L-1);

    }

    UnsignedInteger access() {
        //the actual access process => see the alg in the paper (Figure 1: Accesss), it should call evict() above
    }

    UnsignedInteger read() {
       //read of a row
    }

    void write() {
       //write of a row
    }
};