#ifndef _H_SEGMENTATION
#define _H_SEGMENTATION

#include "../AIBase.h"
#include "../MyUtils.h"

namespace SegmentationN {

class Segmentation : public AI_BASE {
public:
    Segmentation(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig);
    virtual ~Segmentation();

    virtual OUT_TYPE getOutputType() override; 
    virtual cv::Mat doPostProcessMat() override; 
    virtual void setParam(SET_PARAM type, float const * const value, int size) override;
    virtual void const* getParam(GET_PARAM type) override;

protected: // var
    int m_nClasses;
    int m_nOutWidth, m_nOutHeight, m_nOutSize;
    cv::Mat m_outMat;
};

}
#endif