#ifndef _H_CUSTOMPP
#define _H_CUSTOMPP

#include <iostream>
#include "stdio.h"
#include "string.h"
#include <unordered_map>
#include <vector>

#include "AI.h"

/**
 * 与专用模型配套的定制化模型后处理
**/ 
#define DAMI_QUAN_LSRATE "Dami_quan_lsrate"// 大米，量化选长短边比例，选梗籼用
#define QUAN_LENGTH_COMPUTOR "Quan_length_computor" // 计算长边、短边的边长
#define CHAGUO_UPDATE_BUFFER_BOX "Chaguo_update_buffer_box" // 更新带缓冲检测结果
#define CHAGUO_UPDATE_SEGREG_MAT "Chaguo_update_segreg_mat" // 更新带缓冲分割+回归+FPGA结果
#define TEST_CPP "Test_CPP" // 测试版定制后处理，方便调试

#define MYFV_A2_CM "MYFV_A2_CM" // 快检仪A2糙米和碾米段定制前处理
#define MYFV_A2_DM "MYFV_A2_DM" // 快检仪A2大米化验室定制前处理

namespace CP {

// 定制化前处理统一接口
cv::Mat doCustomPreProcess(cv::Mat& inputMat, structAlgRet &sAlgRet, AI_BASE *ai_model);
cv::Mat doCustomPreProcess(cv::Mat& inputMat, cv::Mat& inputInfraMat, struArithRice sAlgRice, structAlgRetRice &sAlgRetRice, AI_BASE *ai_model);
// 定制化后处理统一接口
void doCustomPostProcess(std::unordered_map<std::string, std::vector<std::string>>& mapConfig, void* data, AI_BASE *ai_model);

}
#endif
