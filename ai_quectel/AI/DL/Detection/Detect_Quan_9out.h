#ifndef _H_DETECT_QUAN_9OUT
#define _H_DETECT_QUAN_9OUT

#include "Detection.h"

namespace DetectionN {

/*
 * 检测加量化算法：
 * 算法总体与普通检测一致，在读取数据时额外读取量化结果，并记录到BBox中的ex_info中。
 * 后续涉及具体量化值的计算和过滤过程，请在客制化算法中进行定制。
*/
class Detect_Quan_9out: public Detection {
public:
    Detect_Quan_9out(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig);
    virtual ~Detect_Quan_9out();
    virtual void doPostProcessBox(std::vector<BBox> &vecBoxes) override; 
    virtual void getCandidateBoxes(MyLayer& layer_box, MyLayer& layer_cls, MyLayer& layer_qua, int outIndex);
    
protected: // var
    int m_nQuanNum;
};

}

#endif