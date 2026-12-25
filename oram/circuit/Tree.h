#pragma once
#include "Bucket.h"
#include "Stash.h"
#include <vector>
using namespace std;

//tree: structure that holds table rows -> in a vector (array but flexible, can randomly add things in between elements)
struct Tree {
    int L; //num of levels
    vector<Bucket> buckets; //1 bucket = Z blocks of data ~ paper uses 2

    static Tree createTree(Context& Context, int L, int Z) {
        int numBuckets = 1 << L; //2^L
        vector<Bucket> bucketList(numBuckets, Bucket::createBucket(Context, Z));
        Tree tree;
        tree.L = L;
        tree.buckets = bucketList;
        return tree;
    }

    //method gets index of a particular bucket based on specified level & leaf
    //note: this is based on following convention of order:
        //- levels ordered 1 - L from top to bottom
        //- nodes ordered 1 - N from top to bottom, left to right
    //the mechanics: x << y shifts x by y places to left -> essentially like multiplying 2^y
    //1 << (level - 1) = 2^(level -1)
    // leaf >> (L - level) = 2^(level - 1) + floor(l/2^(L - level))
    //add that => we get the index of the bucket we asked for
    //ps i wrote this at 3 am, might not make sense, but the paper says it does
    //i think
    int getBuckeIndex(int level, int leaf) {
        return (1 << (level - 1)) + (leaf >> (L - level));
    }

    //get a path from root to leaf (label) ~ this also included the 0 level which is the stash as it counts in eviction
    //path[0] = the stash slots
    //path[1] = the buckets in level 1 (root, one bucket)
    //etc
    vector<vector<Block>> getPath(Stash& stash, int leaf) {
        vector<vector<Block>> path(L + 1);
        path[0] = stash.slots;
        for (int level = 1; level <= L; level++) {
            path[level] = buckets[getBuckeIndex(level, leaf)].slots;
        }
        return path;
    }

    //writes the param's path into the corresponding path of the tree
    //done after blockss are moved or changed at osme point during access
    void writePath(Stash& stash, int leaf, vector<vector<Block>> path) {
        stash.slots = path[0];
        for (int level = 1; level <= L; level++) {
            buckets[getBuckeIndex(level, leaf)].slots = path[level];
        }
    }
};