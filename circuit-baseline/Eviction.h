#pragma once
#include "types.h"
#include "Block.h"
#include <vector>
//class for eviction (= moving blocks down the tree). point of eviction = empty the stash & free up space in upper part of tree for next round

//NOTE on constant(): 
//my understanding of constant() cause the emp documentation is bad
//constant(context, normal_num) -> nums like src, goal are secret and only operate
//with some session's context of resources etc. (e.g. gates in garbled circuits have designated wires etc.)
//we need a num that exists in that context & is also emp number so it can be compared with other things in this process
// so we take normal_num like i and make it an emp num thyat can be used in that context
// this way they can be compared/operated on via garbled circuits... idk smth like that

//NOTE: select() is EMP's secret version of if 
 //a.select(b, c) = same as saying, do c if b is true, otherwise a (or in c++ => outcome = b ? c : a)
   


/**
 * deepest[i] = el
 * -> block for level i comes from level = el
 * note: i = 0 is the stack
 * 
 * 
 */
inline std::vector<SignedInteger> prepareDeepest(Context& Context, std::vector<SignedInteger> depth, int L) {

    //fill deepest with "none" (L + 1 cause stash + the num of levels)
    std::vector<SignedInteger> deepest(L+1, SignedInteger::constant(Context, -1));
    //where the best block found so far is
    SignedInteger srcLevel = SignedInteger::constant(Context, -1);
    //goalLevel => how deep the block at i can go (how far its path overlaps the eviction path)
    SignedInteger goalLevel = SignedInteger::constant(Context, -1);

    auto stashHasBlocks = depth[0] > SignedInteger::constant(Context, -1); //are there any blocks left in stash?
    //we are doing a running maximuim -> like finding the biggest num in list. to start we make a block in stash the "best"
    srcLevel = srcLevel.select(stashHasBlocks, SignedInteger::constant(Context, 0));//if stash not empty, make this level "best" for now
    //for now, the best block can go to 0 at most 
    goalLevel = goalLevel.select(stashHasBlocks, depth[0]);

    //for each level -> find the source level of a block that can go deepest on the current path 0 -> i
    for (int i = 1; i <= L; i++) {
        //make the num i into circuit num so we can compare it with secret values
        SignedInteger currentLevel = SignedInteger::constant(Context, i);
        //record whichever level has the block that can go deepest at this point
        deepest[i] = deepest[i].select(goalLevel >= currentLevel, srcLevel);
        //src level => the level where the best block is now
        srcLevel  = srcLevel.select(depth[i] > goalLevel, currentLevel);
        //goal level = save the possible depth of the new best block
        goalLevel = goalLevel.select(depth[i] > goalLevel, depth[i]);
 
    }

    return deepest;
}

/**
 * target[i] = el
 * -> block from level = i goes to level = el 
 */
inline std::vector<SignedInteger> target(Context& Context, std::vector<SignedInteger> deepest, std::vector<SecretBit> hasEmpty, int L){
    //list of results (vector) -> the target list, set to none for now
    std::vector<SignedInteger> target(L+1, SignedInteger::constant(Context, -1));
    //src level = level where a block will be taken from for current move in the loop
    SignedInteger srcLevel = SignedInteger::constant(Context, -1);
    // dest = destination where that block will go
    SignedInteger destLevel = SignedInteger::constant(Context, -1);
    //form bottom of path until stash
    for (int i = L; i >= 0; i--){
        SignedInteger currentLevel = SignedInteger::constant(Context, i);

        //if current level matches the source level of current block, take the block's destination and write it in target[i]
        target[i] = target[i].select(srcLevel == currentLevel, destLevel);
        //clear the destination field for new planning
        destLevel = destLevel.select(srcLevel == currentLevel, SignedInteger::constant(Context, -1));
        //clear the source field too
        srcLevel = srcLevel.select(srcLevel == currentLevel, SignedInteger::constant(Context, -1));

        //these are just conditions, self explanatory
        auto destinationNone = destLevel == SignedInteger::constant(Context, -1);
        auto targetNotNone = target[i] > SignedInteger::constant(Context, -1);
        auto deepestNotNone = deepest[i] > SignedInteger::constant(Context, -1);
        
        //if i can receive blocks & there is a block that can come
        // -> source = the deepest[i] (where block for i comes from)
        // -> dest = current i (where it goes)
        srcLevel = srcLevel.select(((destinationNone & hasEmpty[i]) | targetNotNone) & deepestNotNone, deepest[i]);
        destLevel = destLevel.select(((destinationNone & hasEmpty[i]) | targetNotNone) & deepestNotNone, currentLevel);
    }

    return target;

}

/**
 * takes:
 * - path: the path that will undergo eviction (starts from stash)
 * - depth: array with i => block at i, el => deepest level it's allowed to go
 * - blockDepth[i][j] => deepest level to which a block from blockDepth[slot][level] is allowed to go
 * - hasEmpty => bool (secretbit in this case) if level i has empty place 
 * - L = number of the levels in tree
 * 
 * 
 * returns: nothing, just does the move around of blocks (it's the one time expensive pass)
 */
inline void evictOnceFast(Context& Context, std::vector<std::vector<Block>>& path, std::vector<SignedInteger> depth, std::vector<std::vector<SignedInteger>> blockDepth, std::vector<SecretBit> hasEmpty, int L) {

    //gets the vectors deepest[i] and targets[i]
    std::vector<SignedInteger> deepest = prepareDeepest(Context, depth, L);
    std::vector<SignedInteger> targets = target(Context, deepest, hasEmpty, L);

    //creating the dummy block - we start with that during eviction
    Block dummy;
    dummy.isDummy = SecretBit::constant(Context, true);
    dummy.address = UnsignedInteger::constant(Context, 0);
    dummy.leaf = UnsignedInteger::constant(Context, 0);
    dummy.data = UnsignedInteger::constant(Context, 0);
    Block currentlyHold = dummy;
    SignedInteger destLevel = SignedInteger::constant(Context, -1);

    //start from stash -> down to level L 
    for (int i = 0; i <= L; i++) {
        SignedInteger currentLevel = SignedInteger::constant(Context, i);
        Block toWrite = dummy; //toWrite => the block to place into the current i level

        //if statement: if a real block is carried and this level is its destion => it becomes toWrite for this level i and the carried + dest fields are cleared
        auto reachedWriteLevel = !currentlyHold.isDummy & (destLevel == currentLevel); 
        toWrite = toWrite.select(reachedWriteLevel, currentlyHold); 
        currentlyHold = currentlyHold.select(reachedWriteLevel, dummy); 
        destLevel = destLevel.select(reachedWriteLevel, SignedInteger::constant(Context, -1)); 

        
        auto targetNotNone = targets[i] > SignedInteger::constant(Context, -1); //is there target for this destion i ?
        auto alreadyRemoved = SecretBit::constant(Context, false); //used to ensure only one block is removed per level (not multiple)
        
        //goes through each bucket of this level i (each slot is checked ever time -> oblivious, no pattern detectable)
        //-> deepest[i] claims that at level i we have AT LEAST ONE block that can go the deepest on the path
        // this loop picks the first that matches that goal depth => "carries" it
        //marks its previous slot as empty in the path => means it's taken out
        //changes already removed because of that  -> no other slot will be evaluated
        //IMPORTANT: we only change the isDummy to yes for the bloock => the old data is not tampered with at this moment cause it's expensive and useless
        //  reason: this is how ObliVM that the paper quotes does it. in my understanding -> it is because removing it is unnecessary expense we don't need
        //          if something in the oram code checks on access wheter this slot is dummy -> it will not return the data
                    //the data is secret anyways so no one can read it jusst likie that
                    // only a write can rewrite the data and that should be eonugh
        for (int j = 0; j < path[i].size(); j++) {
            auto isDeepestBlock = targetNotNone & !path[i][j].isDummy & (blockDepth[i][j] == depth[i]) & !alreadyRemoved;
            currentlyHold = currentlyHold.select(isDeepestBlock, path[i][j]);
            path[i][j].isDummy = path[i][j].isDummy.select(isDeepestBlock, SecretBit::constant(Context, true));
            alreadyRemoved = alreadyRemoved|isDeepestBlock;
        }
        destLevel = destLevel.select(targetNotNone, targets[i]);

        //we place the block we end up having in toWrite to the first empty place in the path
        auto placed = SecretBit::constant(Context, false);
        for (int j = 0; j < path[i].size(); j++) {
            auto shouldPlace = !toWrite.isDummy & path[i][j].isDummy & !placed;
            path[i][j] = path[i][j].select(shouldPlace, toWrite);
            placed = placed|shouldPlace;
        }
    }
}

//reverses bits - this was something in paper for the deterministic eviction that calls oneTimeEviction()
//could be placed int he oram file because that's the thing i started writing the deterministic eviction in to call the one time from here
//but it's up to the people who finish the code
//purpose: revesrses bits -> 1000 => 0001
inline uint32_t bitrev(uint32_t n, int bits){
    uint32_t reversed = 0;
    for (int i = 0; i < bits; i++){
        reversed <<= 1;
        reversed |= n & 1;
        n >>= 1;
    }

    return reversed;
}





