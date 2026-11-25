#ifndef _H_CHAGUO_CP
#define _H_CHAGUO_CP
#include "AI.h"

namespace CP {
namespace ChaGuo {

void updateBufferBox(std::vector<BBox>& vecBoxes, int model_input_height, int new_rows, int cross_rows);

void updateSegRegMat(cv::Mat &segMat, cv::Mat &regMat, int outHeight, int newRows, int crossRows, int sampleRate); // 拼图方案更新输出Mat

} // namespace ChaGuo
} // namespace CP



#endif