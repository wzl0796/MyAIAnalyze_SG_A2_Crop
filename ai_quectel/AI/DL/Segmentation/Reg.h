#ifndef _H_REG
#define _H_REG

#include "Segmentation.h"

namespace SegmentationN {

class Reg: public Segmentation {
public:
    Reg(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig);
    virtual ~Reg();

    virtual void setParam(SET_PARAM type, float const * const value, int size) override;
    virtual const void* getParam(GET_PARAM type) override;

    virtual cv::Mat doPostProcessMat() override;

protected: // var
    cv::Mat m_regMat;
    float m_regThr;
    int m_nBadPointNum;

    int m_nCrossRows;
    int m_nNewRows;
    int m_nSampleRate=1;
};

}
#endif