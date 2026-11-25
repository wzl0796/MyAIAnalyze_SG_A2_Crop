#pragma once

#include <vector>
#include <memory>
#include <string>
#include <future>
#include <opencv2/opencv.hpp>

using namespace std;  

enum Precsion{
    FP32,
    FP16,
    INT8
};

struct Config{
    std::string model="";
    Precsion mode=FP16;
    float scoreThre=0.1;
    float nmsThre=0.5;
    int maxBatchSize=16;
};

struct Result{       
    float left, top, right, bottom, prob;
    int id;

    Result() = default;

    Result(float left, float top, float right, float bottom, float prob, int id) 
    :left(left), top(top), right(right), bottom(bottom), prob(prob), id(id){}
};

typedef std::vector<Result> BatchResult;

class Infer{
public:
    virtual vector<shared_future<BatchResult>> infer(const vector<cv::Mat>& images)=0;
};

class Detector{
public:
    Detector(Config& config);
    ~Detector(){};

    std::vector<shared_future<BatchResult>> detect(const std::vector<cv::Mat>& imgs);
private:
    Config config_;
    std::shared_ptr<Infer> model_;
};
