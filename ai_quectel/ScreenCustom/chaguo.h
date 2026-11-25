#ifndef _H_CHAGUO
#define _H_CHAGUO

#include "AI.h"
#include "AIAgent.h"

namespace ScreenCustom {
namespace ChaGuo {

void mergeSegRegFpga(cv::Mat& segMat, cv::Mat fpgaMat, cv::Mat regMat, int nBadPointNum, int nClass);

}
}
#endif