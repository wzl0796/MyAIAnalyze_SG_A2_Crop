#include "model.hpp"
#include "bmutility.h"
#include "bmutility_image.h"
#include <fstream>

MODEL::MODEL(const std::string &bmodel, float *threshold_prob, float threshold_nms) {
    // create device handle_
    bm_dev_request(&bm_handle_, 0);

    // create inference runtime handle
    p_bmrt_ = bmrt_create(bm_handle_);
    if (p_bmrt_ == NULL) {
        std::cout << "ERROR: get handle failed" << std::endl;
        exit(-1);
    }

    bool flag = bmrt_load_bmodel(p_bmrt_, bmodel.c_str());
    if (!flag) {
        std::cout << "Error: failed to load bmodel [" << bmodel << "] " << std::endl;
        exit(-1);
    }

    // get network name
    bmrt_get_network_names(p_bmrt_, &net_names_);
    auto net_info = bmrt_get_network_info(p_bmrt_, net_names_[0]);
    bm_image_data_format_ext data_type = DATA_TYPE_EXT_1N_BYTE_SIGNED;
    if(threshold_nms<0) threshold_nms = 0.5;
    threshold_nms_ = threshold_nms;
    threshold_nmsv5_ =(1.0+ threshold_nms)/threshold_nms;
    if (BM_FLOAT32 == net_info->input_dtypes[0]) {
        int8_flag_ = false;
        data_type = DATA_TYPE_EXT_FLOAT32;
    } else {
        int8_flag_ = true;
    }


    auto &input_shape = net_info->stages[0].input_shapes[0];
    output_num_ = net_info->output_num;
    fm_size_ = new int[output_num_ * 2];
    for (int i = 0; i < output_num_; i++) {
        auto &output_shape = net_info->stages[0].output_shapes[i];
        classes_num_ = output_shape.dims[2] - 4;
        int count = bmrt_shape_count(&output_shape);
        float *out = new float[count];
        outputs_.push_back(out);
        fm_size_[i * 2] = output_shape.dims[2];
        fm_size_[i * 2 + 1] = output_shape.dims[1];
        output_sizes_.push_back(output_shape.dims[1] * output_shape.dims[2]);
//   	delete []out;out=NULL;
     }

    batch_size_ = input_shape.dims[0];
    num_channels_ = input_shape.dims[1];
    net_h_ = input_shape.dims[2];
    net_w_ = input_shape.dims[3];
    input_shape_ = {4, {batch_size_, 3, net_h_, net_w_}};
    threshold_prob_ = new float[classes_num_];
    memcpy(threshold_prob_, threshold_prob, sizeof(float) * classes_num_);

    float fMinScore=1.0;
    for (int i = 0; i < classes_num_; i++)
    {
    	if (fMinScore>threshold_prob_[i])
    	{
    		fMinScore = threshold_prob_[i];
    	}
    }
    threshold_min_socre_ = fMinScore;
    if (threshold_min_socre_<0.01) threshold_min_socre_ = 0.1;//默认值

    output_scale_ = new float[output_num_];
    for (int i = 0; i < output_num_; i++) {
        output_scale_[i] = net_info->output_scales[i];
    }

    float input_scale = 1.0/255;// normalization
    if (int8_flag_)
        input_scale *= net_info->input_scales[0];
    convert_attr_.alpha_0 = input_scale;// channel 0
    convert_attr_.beta_0 = 0;
    convert_attr_.alpha_1 = input_scale;// channel 1
    convert_attr_.beta_1 = 0;
    convert_attr_.alpha_2 = input_scale;// channel 2
    convert_attr_.beta_2 = 0;

    scaled_inputs_ = new bm_image[batch_size_];
    bm_status_t ret = bm::BMImage::create_batch(bm_handle_, net_h_, net_w_, FORMAT_BGR_PLANAR, data_type, scaled_inputs_, batch_size_, 1, false, true);
    assert(BM_SUCCESS == ret);

    input_tensor_.shape.num_dims=4;
    input_tensor_.shape.dims[0] = batch_size_;
    input_tensor_.shape.dims[1] = 3;
    input_tensor_.shape.dims[2] = net_h_;
    input_tensor_.shape.dims[3] = net_w_;
    input_tensor_.dtype = net_info->input_dtypes[0];
    input_tensor_.st_mode = BM_STORE_1N;
    input_tensor_.device_mem = bm_mem_null();

    int size = bmrt_tensor_bytesize(&input_tensor_);
    ret = bm_malloc_device_byte_heap_mask(bm_handle_, &input_tensor_.device_mem, 7, size);
    assert(BM_SUCCESS == ret);
    ret = bm_image_attach_contiguous_mem(batch_size_, scaled_inputs_, input_tensor_.device_mem);
    assert(BM_SUCCESS == ret);

    output_tensor_ = new bm_tensor_t[output_num_];


//    scaled_inputs_ = new bm_image[batch_size_];
//    bm_status_t ret = bm_image_create_batch(bm_handle_,
//                                            net_h_,
//                                            net_w_,
//                                            FORMAT_BGR_PLANAR,
//                                            data_type,
//                                            scaled_inputs_,
//                                            batch_size_);
//    if (BM_SUCCESS != ret) {
//        std::cerr << "ERROR: bm_image_create_batch failed" << std::endl;
//        exit(-1);
//    }

    ts_ = nullptr;

    struct bm_misc_info misc_info;
//    auto start = std::chrono::steady_clock::now();
    ret = bm_get_misc_info(bm_handle_, &misc_info);
  //  auto end = std::chrono::steady_clock::now();
  //  std::cout << "misc cost " << std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() << " micro sec"<< std::endl;
    assert(BM_SUCCESS == ret);
    can_mmap_ = misc_info.pcie_soc_mode == 1;
}

MODEL::~MODEL() {
    delete[]threshold_prob_ ;threshold_prob_ =NULL;
    delete[]fm_size_;fm_size_=NULL;
    bm_image_destroy_batch(scaled_inputs_, batch_size_);
    if (scaled_inputs_)
        delete[]scaled_inputs_;

    for (size_t i = 0; i < outputs_.size(); i++)
        delete[] reinterpret_cast<float *>(outputs_[i]);
//    for (size_t i = 0; i < output_num_; i++) {
  //      bm_free_device(bm_handle_, output_tensor_[i].device_mem);
   // }
    delete[] output_tensor_;
    delete[] output_scale_;
    free(net_names_);
    bmrt_destroy(p_bmrt_);
    bm_dev_free(bm_handle_);
}

void MODEL::changeThreshold(float *threshold_prob) {
    memcpy((void *) threshold_prob_, (void *) threshold_prob, sizeof(float) * classes_num_);
    float fMinScore=1.0;
    for (int i = 0; i < classes_num_; i++)
    {
    	if (fMinScore>threshold_prob_[i])
    	{
    		fMinScore = threshold_prob_[i];
    	}
    }
    threshold_min_socre_ = fMinScore;
    if (threshold_min_socre_<0.01) threshold_min_socre_ = 0.1;//默认值
}

int MODEL::getNetH() const
{
    return this->net_h_;
}

void MODEL::preprocess(bm_image &input, bm_image &output) {
    bm_image_create(bm_handle_, net_h_, net_w_, FORMAT_BGR_PLANAR, DATA_TYPE_EXT_1N_BYTE, &output, NULL);
    bmcv_rect_t crop_rect = {0, 0, input.width, input.height};
    bmcv_image_vpp_convert(bm_handle_, 1, input, &output,&crop_rect,BMCV_INTER_LINEAR);
}

void MODEL::preForward(std::vector<cv::Mat> &images) {
    if (batch_size_ != images.size()) {
        std::cout << " >> Invalid Number of Input Cameras, Please Check it Carefully!" << std::endl;
        throw false;
    }


    std::vector<bm_image> processed_imgs;
    for (size_t i = 0; i < images.size(); i++) {
        /*如果有p1 p2 p3分别指向rgb三个planar
        uchar *p1 = nullptr, *p2 = nullptr, *p3 = nullptr;
        unsigned char *buf[] = {p1, p2, p3};
        bm_image bmimg;
        bm_image_create(bm_handle_, 192, 1024, FORMAT_BGR_PACKED,
                        DATA_TYPE_EXT_1N_BYTE, &bmimg);
        processed_imgs.push_back(processed_img);
         */

        /* 普通情况 */
        bm_image bmimg;
        bm_image processed_img;
        cv::bmcv::uploadMat(images[i]);
        bm_image_from_mat(bm_handle_, images[i], bmimg);
        preprocess(bmimg, processed_img);
        bm_image_destroy(bmimg);
        processed_imgs.push_back(processed_img);
    }

    bmcv_image_convert_to(bm_handle_, batch_size_, convert_attr_, &processed_imgs[0], scaled_inputs_);

    for (size_t i = 0; i < images.size(); i++)
        bm_image_destroy(processed_imgs[i]);

//    char save_path[256];
  //  snprintf(save_path, 256, "output2.bmp");
   // bm_image_write_to_bmp(scaled_inputs_[0], save_path);

}

bool MODEL::forward() {
    //return bm_inference(p_bmrt_, scaled_inputs_, outputs_, input_shape_, reinterpret_cast<const char *>(net_names_[0]));
    bool ok = bmrt_launch_tensor_ex(p_bmrt_, reinterpret_cast<const char *>(net_names_[0]), &input_tensor_, 1,
                                    output_tensor_, output_num_, false, false);
    if (!ok) {
        std::cout << "bm_launch_tensor_ex() failed=" << std::endl;
        return ok;
    }
    bm_thread_sync(bm_handle_);
    return ok;
}


std::vector<detection> MODEL::cpu_nms_v5(std::vector<detection> &bboxes) {
    std::vector<detection> result;
    if (bboxes.size() == 0)
        return result;
    unsigned int box_size = bboxes.size();
 
    // sort
    //auto start = std::chrono::steady_clock::now();
    std::stable_sort(bboxes.begin(), bboxes.end(), [=](const detection &left, const detection &right) {
        return left.prob > right.prob;
    });
    //auto end =std::chrono::steady_clock::now();
//    std::cout << "sort size: " << bboxes.size() << "\t, cost us: "
//              << std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() << std::endl;
 
    // prepare
   // start = std::chrono::steady_clock::now();
    std::vector<bool> valid_index;
    for (unsigned int i = 0; i < box_size; ++i) {
        valid_index.push_back(true);
    }
    float* box_array = new float[box_size * 5];
    memset(box_array, 0, sizeof(float) * box_size * 5);
    for (unsigned int i = 0; i < box_size; ++i) {
        //memcpy(box_array + i * 4, &bboxes[i], sizeof(float) * 4);
        box_array[i*5] =   (bboxes[i].x - bboxes[i].w) / 2.f;
        box_array[i*5+1] = (bboxes[i].y - bboxes[i].h) / 2.f;
        box_array[i*5+2] = (bboxes[i].x + bboxes[i].w) / 2.f;
        box_array[i*5+3] = (bboxes[i].y + bboxes[i].h) / 2.f;
        box_array[i*5+4] = bboxes[i].w * bboxes[i].h;
    }
    //end =std::chrono::steady_clock::now();
//    std::cout << "prepare cost us: "
//              << std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() << std::endl;
 
   // start = std::chrono::steady_clock::now();
    
    for (unsigned int m = 0; m < box_size; ++m) {
        if (!valid_index[m]) continue;
        result.push_back(bboxes[m]);
        for (unsigned int n = m + 1; n < box_size; ++n) {
            if (!valid_index[m]) continue;
           // ++g_COUNTER;
            // computer
            float *lbox = box_array + 5*m;
            float *rbox = box_array + 5*n;
            float interBox[] = {
                std::max(lbox[0] , rbox[0]),
                std::max(lbox[1] , rbox[1]),
                std::min(lbox[2] , rbox[2]),
                std::min(lbox[3] , rbox[3]),
            };
            if (interBox[1] >= interBox[3] || interBox[0] >= interBox[2])
                continue;
            float interBoxS = (interBox[3] - interBox[1] + 1) * (interBox[2] - interBox[0] + 1);
            if (interBoxS * threshold_nmsv5_ > (lbox[4] + rbox[4])) {
                valid_index[n] = false;
            }
        }
    }
    delete []box_array;box_array=NULL;
   // end =std::chrono::steady_clock::now();
//    std::cout << "for2 cost us: "
//              << std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() << std::endl;
//    std::cout << "conuter:" << g_COUNTER << std::endl;
    return result;
}

std::vector<detection> MODEL::nms(std::vector<detection> &bboxes) {
    std::vector<detection> result;
    if (bboxes.size() == 0)
        return result;
   // auto start = std::chrono::steady_clock::now();
    int box_size = bboxes.size();
    auto iouCompute = [](float *lbox, float *rbox) {
        if(((lbox[0]+lbox[2])<rbox[0]) || ((lbox[1]+lbox[3])<rbox[1]) ||((rbox[0]+rbox[2])<lbox[0]) || ((rbox[1]+rbox[3])<lbox[1]) ) return 0.0f;

        float interBox[] = {
                std::max(lbox[0] - lbox[2] / 2.f, rbox[0] - rbox[2] / 2.f),
                std::max(lbox[1] - lbox[3] / 2.f, rbox[1] - rbox[3] / 2.f),
                std::min(lbox[0] + lbox[2] / 2.f, rbox[0] + rbox[2] / 2.f),
                std::min(lbox[1] + lbox[3] / 2.f, rbox[1] + rbox[3] / 2.f),
        };

        if (interBox[1] >= interBox[3] || interBox[0] >= interBox[2])
            return 0.0f;

        float interBoxS = (interBox[3] - interBox[1] + 1) * (interBox[2] - interBox[0] + 1);
        return interBoxS / (lbox[2] * lbox[3] + rbox[2] * rbox[3] - interBoxS);
    };

    std::sort(bboxes.begin(), bboxes.end(), [=](detection &left, detection &right) {
        return left.prob > right.prob;
    });

    for (unsigned int m = 0; m < bboxes.size(); ++m) {
        result.push_back(bboxes[m]);
        for (unsigned int n = m + 1; n < bboxes.size(); ++n) {
            if (iouCompute((float *) (&bboxes[m]), (float *) (&bboxes[n])) > threshold_nms_) {
                bboxes.erase(bboxes.begin() + n);
                --n;
            }
        }
    }
    return result;
}



std::vector<detection> MODEL::detection_process(std::vector<float *> &blobs, float *threshold_prob) {
    int step = 4 + classes_num_;
    std::vector<detection> result;
//    for (size_t i = 0; i < blobs.size(); i++) {
   // auto start = std::chrono::steady_clock::now();

    for (size_t i = 0; i < blobs.size(); i++) {
        int size = fm_size_[2 * i] * fm_size_[2 * i + 1]; 
    for (int j = 0; (j + step) < size; j = j + step) {
           auto prob = std::max_element(blobs[i] + 4 + j, blobs[i] + 4 + classes_num_ + j);
           if (*prob < threshold_min_socre_)
                    continue;
            int label = std::distance(blobs[i] + 4 + j, prob);
     //if(label==13)
            //continue;
            float threshold = *(threshold_prob + label);
            if (threshold != 0) {
                if (*prob < threshold)
                    continue;
                detection det;
                det.x = blobs[i][0 + j];
                det.y = blobs[i][1 + j];
                det.w = blobs[i][2 + j];
                det.h = blobs[i][3 + j];
                det.prob = *prob;
                det.label = label;
                result.push_back(det);
            }
        }

        std::vector<std::vector<detection>> split_bboxes(classes_num_);
        for (auto &box: result)
            split_bboxes.at(box.label).push_back(box);
        result.clear();
  
        for (auto &boxes: split_bboxes) {
//            // CPU
  //          boxes = nms(boxes);
            boxes = cpu_nms_v5(boxes);
            //BMCV NMS
            result.insert(result.end(), boxes.begin(), boxes.end());
        }
    }
    return result;

}
std::vector<std::vector<detection>> MODEL::postForward() {
    //yolov3_detect_out();
    std::vector<std::vector<detection>> det_results;
    std::vector<bm::BMNNTensorPtr> vTensorPtrs;
    for (int i = 0; i < output_num_; i++) {
        bm::BMNNTensorPtr  pTensor = std::make_shared<bm::BMNNTensor>(bm_handle_, "", output_scale_[i], &output_tensor_[i], can_mmap_);
        vTensorPtrs.push_back(pTensor);
    }
    for (int i = 0; i < batch_size_; i++) {
        std::vector<float *> blobs;
        for (int j = 0; j < output_num_; j++) {
            blobs.push_back(reinterpret_cast<float *>(vTensorPtrs[j]->get_cpu_data()) + output_sizes_[j] * i);
        }
        std::vector<detection> det_result = detection_process(blobs, threshold_prob_);
        det_results.push_back(det_result);
    }
    if(output_tensor_->device_mem.size > 0)
        bm_free_device(bm_handle_, output_tensor_->device_mem);
    return det_results;
}

std::vector<detection> MODEL::IsBad(std::vector<detection>& vDets,cv::Mat& mImg,int nGoodFlag,int nPointNum)
{
	std::vector<detection> rst;
    //for(int i=0;i<vDets.size();i++)
    for (auto &box : vDets)
    {
    	//detection box = vDets[i];
    	if (box.label != nGoodFlag)  
    	{ rst.push_back(box);}
    	else{
    		int x1 = box.x;int y1 = box.y;
    		int x2 = box.x+box.w;int y2 = box.y+box.h;
	    	if (x1<1)  x1=1;
	    	if (y1<1)  y1=1;
	    	if (x2>mImg.cols-1)  { x2 = mImg.cols-1; }
	    	if (y2>mImg.rows-1)  { y2 = mImg.rows-1; }
	    	//std::cout<<x1<<","<<x2<<",,"<<y1<<","<<y2<<std::endl;
	        if(cv::countNonZero(mImg(cv::Range(y1,y2),cv::Range(x1,x2)))>nPointNum)
	        {
	            rst.push_back(box);
	        }
   		}
    }
    return rst;
}

std::vector<std::vector<detection>> MODEL::postForward(std::vector<cv::Mat>& vecImg,int nGoodFlag,int nPointNum) 
{
    std::vector<std::vector<detection>> det_results;
    
    std::vector<bm::BMNNTensorPtr> vTensorPtrs;
    for (int i = 0; i < output_num_; i++) {
        bm::BMNNTensorPtr  pTensor = std::make_shared<bm::BMNNTensor>(bm_handle_, "", output_scale_[i], &output_tensor_[i], can_mmap_);
        vTensorPtrs.push_back(pTensor);
    }
    for (int i = 0; i < batch_size_; i++) {
        std::vector<float *> blobs;
        for (int j = 0; j < output_num_; j++) {
            blobs.push_back(reinterpret_cast<float *>(vTensorPtrs[j]->get_cpu_data()) + output_sizes_[j] * i);
        }
        std::vector<detection> det_result = detection_process(blobs, threshold_prob_);
        if (vecImg.size()==batch_size_) //满足条件判断
        {
        	det_result = IsBad(det_result,vecImg[i],nGoodFlag,nPointNum);
        	det_results.push_back(det_result);
        }else det_results.push_back(det_result);
    }
    if(output_tensor_->device_mem.size > 0)
        bm_free_device(bm_handle_, output_tensor_->device_mem);
    return det_results;
}

bool MODEL::detect(std::vector<cv::Mat> &images, std::vector<std::vector<detection>> &res) {
    preForward(images);
    bool status = forward();
    if (!status) {
        std::cout << ">> Inference Failed" << std::endl;
        return false;
    }
    res = postForward();
    return true;
}


int MODEL::getBatchSize() {
    return batch_size_;
}


void MODEL::enableProfile(TimeStamp *ts) {
    ts_ = ts;
}

