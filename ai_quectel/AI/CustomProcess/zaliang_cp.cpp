#include "zaliang_cp.h"
#include <math.h>

// 在葵花选长短过程中，计算长边、短边的长度
void CP::ZaLiang::updateQuanBoxLength(std::vector<BBox>& vecBoxes) {
    for (BBox& box: vecBoxes) {
        float dig_len = sqrt(pow(box.bh, 2) + pow(box.bw, 2));
        box.ex_info[0] = box.ex_info[0] * dig_len;
        box.ex_info[1] = box.ex_info[1] * dig_len;
        box.ex_info[2] = dig_len;
    }
}