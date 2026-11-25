#include "AI.h"
#include "common.h"

void ScreenCustom::Common::shrinkBoxes(std::vector<BBox>& vecBoxes, float* rates, int size) {
    for (BBox& box: vecBoxes) {
        if (box.label >= size) {
            printf("box label out of range, label %d vs size %d\n", box.label, size);
            continue;
        }
        box.bh = box.bh * rates[box.label];
        box.bw = box.bw * rates[box.label];
    }
}