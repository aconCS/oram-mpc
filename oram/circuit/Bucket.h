#pragma once
#include "Block.h"
#include <vector>
using namespace std;

//bucket = node in a tree. it has slots. one slot = one data block = one row in table. paper uses numBlocks = 2 in one bucket
struct Bucket {
    vector<Block> slots;

    static Bucket createBucket(Context& Context, int Z) {
        vector<Block> dummySlots(Z, Block::createDummy(Context));
        Bucket bucket;
        bucket.slots = dummySlots;
        return bucket;
    }
};