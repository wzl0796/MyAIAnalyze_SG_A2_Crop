#ifndef _H_DL_CUSTOM_KUIHUA
#define _H_DL_CUSTOM_KUIHUA

#include "../Detection/Detection.h"
#include "../Detection/Detect_Quan_9out.h"

namespace DL_CUSTOM_N {

/*
 * 葵花形色同选定制算法算法：
 * 葵花缺陷色选的同时进行长短筛选，使用俩个模型分别进行色选、形选。
 * 首先集成通用色选模型，额外初始化检测加量化改进模型用于形选。
 * 得到二者结果后需进行合并。
 * 全选模型预测标签为0，色选模型标签在原基础上+1
*/
class Kuihua_XSTX final: public DetectionN::Detection {
public:
    Kuihua_XSTX(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig);
    virtual ~Kuihua_XSTX();
    virtual uint8_t* getInputPointer();
    virtual int getModelInputHeight();
    virtual bool doInference() override;
    virtual void doPostProcessBox(std::vector<BBox> &vecBoxes) override;
    virtual void setParam(SET_PARAM type, float const * const value, int size) override;
    virtual const void* getParam(GET_PARAM type) override;
    
protected: // var
    DetectionN::Detect_Quan_9out *m_qModel;
    cv::Mat m_matInput;
    cv::Mat m_matQModelInput;
    cv::Mat m_matResized;
    int m_nScale;
    int m_nBufferSize;
    int m_nBais;
};

}

#endif