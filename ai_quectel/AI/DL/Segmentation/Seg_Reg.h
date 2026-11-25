#ifndef _H_SEG_REG
#define _H_SEG_REG

#include "Segmentation.h"

namespace SegmentationN {

class Seg_Reg: public Segmentation {
public:
    Seg_Reg(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig);
    virtual ~Seg_Reg();

    virtual void setParam(SET_PARAM type, float const * const value, int size) override;
    virtual const void* getParam(GET_PARAM type) override;

    virtual cv::Mat doPostProcessMat() override;

protected: // var
    cv::Mat m_segMat, m_regMat, m_fpgaMat;
    float m_regThr;
    int m_nBadPointNum;
};

}
#endif