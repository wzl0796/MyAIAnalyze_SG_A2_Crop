#ifndef _H_SEG_QUAN
#define _H_SEG_QUAN

#include "Segmentation.h"

namespace SegmentationN {

class Seg_Quan : public Segmentation {
public:
    Seg_Quan(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig);
    virtual ~Seg_Quan();

    virtual cv::Mat doPostProcessMat() override; 
    virtual void setParam(SET_PARAM type, float const * const value, int size) override;

protected: // var
    float* m_pQuanThresh;
    
};

}
#endif