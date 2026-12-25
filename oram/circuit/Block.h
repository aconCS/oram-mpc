#pragma once
#include "types.h"

/*
    Block: block of data. In the paper made of {"index"||"label"||"data"}
    look how we did the lookup in linear -> we also requested index so this should work the same (note on what Kuba said)
    because tree is the same exact array, the elements are just ordered differently to simulate a tree structure so shouldn't change how we access
*/
struct Block {
    SecretBit isDummy;
    UnsignedInteger address; //adress of the table row
    UnsignedInteger leaf; //label = leaf to which it belongs (block is on path root -> this leaf)
    UnsignedInteger data; //the actual patient data


    /*
        Our own version of emp's select that can work with entire blocks.
        => Checks each part of Block against a condition. 
    */
    Block select(SecretBit condition, Block other) {
        Block result;
        result.isDummy = isDummy.select(condition, other.isDummy);
        result.address = address.select(condition, other.address);
        result.leaf = leaf.select(condition, other.leaf);
        result.data = data.select(condition, other.data);
        return result;
    }


    /*
        Constructs a dummy block => used as padding in Circuit Oram for oblivious access.
        Observer doesn't know if the access pattern shows access of real/dummy block & in which order.
    */
    static Block createDummy(Context& Context) {
        Block dummy;
        dummy.isDummy = SecretBit::constant(Context, true);
        dummy.address = UnsignedInteger::constant(Context, 0);
        dummy.leaf = UnsignedInteger::constant(Context, 0);
        dummy.data = UnsignedInteger::constant(Context, 0);
        return dummy;
    }
};