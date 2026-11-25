#ifndef MODEL_HPP
#define MODEL_HPP

#define USE_OPENCV

#include "bm_wrapper.hpp"
#include "utils.hpp"
//#include <boost/algorithm/clamp.hpp>

using namespace std;

struct detection {
    float x;
    float y;
    float w;
    float h;
    float prob;
    int label;
};

class MODEL {
public:
    MODEL(const std::string &bmodel, float *threshold_prob, float threshold_nms);

    ~MODEL();

    bool detect(std::vector<cv::Mat> &images, std::vector<std::vector<detection>> &res);

    void preForward(std::vector<cv::Mat> &images);

    bool forward();

    std::vector<std::vector<detection>> postForward();

    std::vector<std::vector<detection>> postForward(std::vector<cv::Mat>& vecImg,int nGoodFlag,int nPointNum = 0);

    int getBatchSize();

    void enableProfile(TimeStamp *ts);

    void changeThreshold(float *threshold_prob);

    int getNetH() const ;
private:

    void preprocess(bm_image &input, bm_image &output);

    std::vector<detection> nms(std::vector<detection> &bboxes);

    std::vector<detection> cpu_nms_v5(std::vector<detection> &bboxes);

    std::vector<detection> detection_process(std::vector<float *> &blobs, float *threshold_prob);

    std::vector<detection> IsBad(std::vector<detection>& vDets,cv::Mat& mImg,int nGoodFlag,int nPointNum);

      float *threshold_prob_ = nullptr;

    // Context & Runtime
    bm_handle_t bm_handle_;
    void *p_bmrt_;

    // Common configuration
    const char **net_names_;
    float threshold_nms_;
    float threshold_min_socre_;//最小得分，减少耗时
    float threshold_nmsv5_;
    int net_h_;
    int net_w_;
    int classes_num_;
    int batch_size_;
    int num_channels_;


    int *fm_size_;
    float input_scale;
    bm_shape_t input_shape_;
    std::vector<void *> outputs_;
    int output_num_;
    bm_tensor_t  input_tensor_;  // Only support 1 input
    bm_tensor_t *output_tensor_;
    float * output_scale_;
    bool can_mmap_;


    TimeStamp *ts_;

    bool int8_flag_;

    bmcv_convert_to_attr convert_attr_;
    bm_image *scaled_inputs_;
    //std::vector<cv::Mat> images_;
    std::vector<int> output_sizes_;
};

#endif
