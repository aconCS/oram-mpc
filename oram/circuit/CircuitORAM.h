#pragma once
#include "Eviction.h"
#include "Tree.h"
#include "Stash.h"
#include "PositionMap.h"
#include "emp-sh2pc/emp-sh2pc.h"
#include <cmath>
#include <random>
#include <vector>
#include <tuple>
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
    SH2PCSession* session; // the sesssion that two parties are running, this is from emp toolkit

    Context& getCtx() { return session->ctx(); }

    static CircuitORAM createCircORAM(SH2PCSession& session, int N, int Z) {
       CircuitORAM oram;
       oram.session = &session;
       auto& context = session.ctx();
       oram.N = N;
       oram.L = ceil(log2(N)+1);
       oram.Z = Z;
       oram.stashSize = 3*oram.L;
       oram.step = 0;
       oram.tree = Tree::createTree(context,oram.L,oram.Z);
       oram.stash = Stash::createStash(context,oram.stashSize);
       int numLeaves = 1 << (oram.L - 1);
       vector<UnsignedInteger> labels(N);
       for (int i = 0; i < N; i++)
        labels[i] = UnsignedInteger::constant(context, rand() % numLeaves);
       oram.map = PositionMap::createPositionMap(labels);
       return oram;
    }

     // this uses a function from emp tool kit that derives the computed number from the session
    int revealLeaf(UnsignedInteger secretLeaf) {
        int leaf = (int) session->reveal(secretLeaf,PUBLIC).value();
        return leaf;
    }

    //from the paper: the ReadAndRm operation would read every block on the path leading to the leaf node marked label, and fetches and removes the block idx from the path.
    Block readAndRemove(UnsignedInteger address, UnsignedInteger oldlabel) {
        int leaf = revealLeaf(oldlabel);
        auto path = tree.getPath(stash, leaf);
        Block found = Block::createDummy(getCtx());
        for (int i = 0; i <= L; i++) {
            for (int j = 0; j < (int)path[i].size(); j++) {
                auto match = !path[i][j].isDummy & (path[i][j].address == address);
                found = found.select(match, path[i][j]);
                path[i][j].isDummy = path[i][j].isDummy.select(
                    match, SecretBit::constant(getCtx(), true));
            }
        }

        tree.writePath(stash, leaf, path);
        return found;
    }

    //Here is the implementation for the deterministic evic function , it is one of the possible chosen algorithms for eviction
    void evict() {
       int numLeaves = 1 << (L - 1);
       int leaf0 = bitrev((2*step) % numLeaves, L - 1);
       int leaf1 = bitrev((2*step + 1) % numLeaves, L-1);

       // evict path0
       auto path0 = tree.getPath(stash,leaf0);
       auto [depth0, blockDepth0, hasEmpty0] = computeEvictionHelpers( path0, leaf0, L);
       evictOnceFast(getCtx(),path0,depth0,blockDepth0,hasEmpty0,L);
       tree.writePath(stash, leaf0, path0);  // write back BEFORE reading path1

       // evict path1
       auto path1 = tree.getPath(stash,leaf1);
       auto [depth1, blockDepth1, hasEmpty1] = computeEvictionHelpers(path1, leaf1, L);
       evictOnceFast(getCtx(),path1,depth1,blockDepth1,hasEmpty1,L);
       tree.writePath(stash, leaf1, path1);

       step++;
    }

    // this is a helper function for eviction in order to get the parameters depth,blockdepth and hasEmpty for the evictOnceFast function , can be changed for future or moved
    std::tuple<std::vector<SignedInteger>,
               std::vector<std::vector<SignedInteger>>,
               std::vector<SecretBit>>
    computeEvictionHelpers(std::vector<std::vector<Block>>& path, int evictionLeaf, int L) {
        auto& c = getCtx();
        auto evLeaf = UnsignedInteger::constant(c, evictionLeaf);
        std::vector<SignedInteger> depth(L + 1, SignedInteger::constant(c, -1));
        std::vector<std::vector<SignedInteger>> blockDepth(L + 1);
        std::vector<SecretBit> hasEmpty(L + 1, SecretBit::constant(c, false));

        for (int i = 0; i <= L; i++) {
            blockDepth[i].resize(path[i].size(), SignedInteger::constant(c, -1));

            for (size_t j = 0; j < path[i].size(); j++) {
                auto& block = path[i][j];
                // XOR with eviction leaf once; diff < (1 << (L-k)) means
                // the top (k-1) leaf bits agree => block can sit at level k
                auto diff = block.leaf ^ evLeaf;
                for (int k = 1; k <= L; k++) {
                    auto fits = !block.isDummy
                              & (diff < UnsignedInteger::constant(c, 1u << (L - k)));
                    blockDepth[i][j] = blockDepth[i][j].select(fits,
                        SignedInteger::constant(c, k));
                }

                depth[i] = depth[i].select(blockDepth[i][j] > depth[i], blockDepth[i][j]);
                hasEmpty[i] = hasEmpty[i] | block.isDummy;
            }
        }

        return {depth, blockDepth, hasEmpty};
    }

    UnsignedInteger access(UnsignedInteger address,UnsignedInteger newData, SecretBit isWrite) {
        //This function was taken directly from the paper: two distinct buckets are chosen at random from each level to evict from
        int numLeaves = 1 << (L - 1);
        UnsignedInteger newlabel = UnsignedInteger::constant(getCtx(), rand() % numLeaves);
        UnsignedInteger label = map.readAndUpdate(getCtx(),address,newlabel);
        Block block = readAndRemove(address, label);
        block.data = block.data.select(isWrite, newData);
        block.address = address;
        block.leaf = newlabel;
        block.isDummy = SecretBit::constant(getCtx(), false);
        stash.add(getCtx(),block);
        evict();
        return block.data;
    }

    UnsignedInteger read(UnsignedInteger address) {
       //this function works like wrapper for access , the false bool operator means it can read only
        UnsignedInteger dummyData = UnsignedInteger::constant(getCtx(), 0);
        SecretBit isWrite = SecretBit::constant(getCtx(), false);
        return access( address, dummyData, isWrite);
    }

    void write(UnsignedInteger address, UnsignedInteger data) {
       //same idea as for read , but the true operator here is for writing
        SecretBit isWrite = SecretBit::constant(getCtx(), true);
        access( address, data, isWrite);
    }
};