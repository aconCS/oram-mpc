#pragma once
#include "Block.h"
#include <vector>
using namespace std;

//stash sits above the tree that stores the data blocks (block = row in table)
//holds the most recently accessed blocks 
struct Stash {
    vector<Block> slots;

    //creates the stash with dummy blocks initially (empty blocks)
    static Stash createStash(Context& Context, int size) {
        vector<Block> dummySlots(size, Block::createDummy(Context));
        Stash stash;
        stash.slots = dummySlots;
        return stash;
    }

    //method to add block to stash after access
    void add(Context& Context, Block block){
        //btw: SecretBit -> 0 or 1 but secret, it's like secret boolean
        auto isInStash = SecretBit::constant(Context, false);
        for (int i = 0; i < slots.size(); i++){
            auto addBlock = slots[i].isDummy & !isInStash;
            slots[i] = slots[i].select(addBlock, block);
            isInStash = isInStash|addBlock;
        }
    }
};