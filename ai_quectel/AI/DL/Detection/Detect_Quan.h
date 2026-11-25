#ifndef _H_DETECT_QUAN
#define _H_DETECT_QUAN

#include "Detection.h"

namespace DetectionN {

/*
 * 检测加量化算法：
 * 算法总体与普通检测一致，在读取数据时额外读取量化结果，并记录到BBox中的ex_info中。
 * 后续涉及具体量化值的计算和过滤过程，请在客制化算法中进行定制。
*/
class Detect_Quan: public Detection {
public:
    Detect_Quan(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig);
    virtual ~Detect_Quan();
    virtual void getCandidateBoxes(MyLayer& layer, int outIndex) override;
    
protected: // var
    int m_nQuanNum;
};

}

#endif