#pragma once
#include "types.h"
#include <vector>
using namespace std;

struct PositionMap {
    vector<UnsignedInteger> labels;

    //index: address of each block, element: label (the leaf => path->leaf)
    static PositionMap createPositionMap(vector<UnsignedInteger> preAccessLabels) {
        PositionMap map; //map: block - label
        map.labels = preAccessLabels; //label assignment before accessing the table (setup version) 
        return map;
    }

    //on access -> reading a block causes a new label assigned to block.
    // takes block's address + new label for it -> updates the map
    // returns the old label to caller cause it still works with the old one 
    UnsignedInteger readAndUpdate(Context& Context, UnsignedInteger address, UnsignedInteger newLabel) {
        UnsignedInteger oldLabel = UnsignedInteger::constant(Context, 0);
        for (int i = 0; i < labels.size(); i++) {
            SecretBit isTarget = address == UnsignedInteger::constant(Context, i);
            oldLabel = oldLabel.select(isTarget, labels[i]);
            labels[i] = labels[i].select(isTarget, newLabel);
        }
        return oldLabel;
    }
};