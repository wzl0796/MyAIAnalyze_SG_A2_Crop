/****************************************************************************
 *
 *    Copyright (c) 2017 - 2018 by Rockchip Corp.  All rights reserved.
 *
 *****************************************************************************/
#include "segment_rk1808.h"
//float result_buffer[63882];

static void printRKNNTensor(rknn_tensor_attr *attr) {
    printf("index=%d name=%s n_dims=%d dims=[%d %d %d %d] n_elems=%d size=%d fmt=%d type=%d qnt_type=%d fl=%d zp=%d scale=%f\n",
           attr->index, attr->name, attr->n_dims, attr->dims[3], attr->dims[2], attr->dims[1], attr->dims[0],
            attr->n_elems, attr->size, 0, attr->type, attr->qnt_type, attr->fl, attr->zp, attr->scale);
}

bool ifFileExist(string& filename){
    ifstream f(filename.c_str());
    return f.good();
}


bool ifFileRkmodelExist(const char *model_path){
    string tmp_model_path(model_path);
    string tmp_str = "rmodel";
    int str_len = tmp_model_path.length();
    string model_path_suffix = tmp_model_path.substr(str_len-6);
    if(model_path_suffix.compare(tmp_str)){
        return true;
    }
    return false;
}


bool SEGMENT::init_model(const char *model_path)
{
	int input_channels = 3;

    //  init model param
	int model_len = 0;
    DECRYPT decrypt_model;
    model = decrypt_model.decrypt_model(model_path, model_len);
	printf("Success loading model !\n");

	//  init model
	ret = rknn_init(&ctx, model, model_len, 0);
	if(ret < 0){
		printf("rknn_init fail! ret=%d\n", ret);
        return false;
	}
	printf("Success init model !\n");

	// Get Model Input and Output Info ; init Input and Output
	ret = rknn_query(ctx, RKNN_QUERY_IN_OUT_NUM, &io_num, sizeof(io_num));
	if (ret != RKNN_SUCC) {
		printf("rknn_query fail! ret=%d\n", ret);
        return false;
	}
	printf("model input num: %d, output num: %d\n", io_num.n_input, io_num.n_output);
	printf("input tensors:\n");
	rknn_tensor_attr input_attrs[io_num.n_input];
	memset(input_attrs, 0, sizeof(input_attrs));
	for (int i = 0; i < io_num.n_input; i++) {
		input_attrs[i].index = i;
		ret = rknn_query(ctx, RKNN_QUERY_INPUT_ATTR, &(input_attrs[i]), sizeof(rknn_tensor_attr));
		if (ret != RKNN_SUCC) {
			printf("rknn_query fail! ret=%d\n", ret);
            return false;
		}
		printRKNNTensor(&(input_attrs[i]));
		rknn_tensor_attr *in_attr = &(input_attrs[i]);
		in_width = in_attr->dims[0];
		in_height = in_attr->dims[1];
	}
	printf("output tensors:\n");
	rknn_tensor_attr output_attrs[io_num.n_output];
	memset(output_attrs, 0, sizeof(output_attrs));
	for (int i = 0; i < io_num.n_output; i++) {
		output_attrs[i].index = i;
		ret = rknn_query(ctx, RKNN_QUERY_OUTPUT_ATTR, &(output_attrs[i]), sizeof(rknn_tensor_attr));
		if (ret != RKNN_SUCC) {
			printf("rknn_query fail! ret=%d\n", ret);
            return false;
		}
		printRKNNTensor(&(output_attrs[i]));
		rknn_tensor_attr *out_attr = &(output_attrs[i]);
        if((io_num.n_output - 1) == i){
            out_width = out_attr->dims[0];
            out_height = out_attr->dims[1];
            if(out_attr->dims[3]==0)
                multi_flag = true;
            else
                multi_flag = false;
        }
	}
    std::cout<<" post multi :  "<<multi_flag<<std::endl;

	// Set Input Data property
	memset(inputs, 0, sizeof(inputs));
	inputs[0].index = 0;
	inputs[0].type = RKNN_TENSOR_UINT8;
	inputs[0].fmt = RKNN_TENSOR_NHWC;
	inputs[0].size = in_width*in_height*input_channels;
	inputs[0].pass_through=0;// 1 is input to model ( derectly )

	// Set Output Data property
	memset(outputs, 0, sizeof(outputs));
	for (int i = 0; i<io_num.n_output; i++) {
		outputs[i].want_float = true;
		outputs[i].is_prealloc = false;
	}

	//  quantification param
	out_scales.clear();
	out_zps.clear();
	for (int i = 0; i < io_num.n_output; ++i){
		out_scales.push_back(output_attrs[i].scale);
		out_zps.push_back(output_attrs[i].zp);
	}

    for(int n=0; n<ARITH_MAX; n++){
        label_en_[n] = false;
        m_label_dilate_[n] = false;
    }
	return true;
}

int SEGMENT::run_model(cv::Mat img){
	// Set Input Data
	inputs[0].buf = img.data;
	ret = rknn_inputs_set(ctx, io_num.n_input, inputs);
	if(ret < 0) {
		printf("rknn_input_set fail! ret=%d\n", ret);
		return -1;
	}

	// run the detect
	ret = rknn_run(ctx, nullptr);
	if(ret < 0) {
		printf("rknn_run fail! ret=%d\n", ret);
		return -1;
	}

	// Get Output
	ret = rknn_outputs_get(ctx, io_num.n_output, outputs, NULL);
	if(ret < 0) {
		printf("rknn_outputs_get fail! ret=%d\n", ret);
		return -1;
	}
	return 1;
}

int SEGMENT::run_model(char *data){
    // Set Input Data
    inputs[0].buf = data;
    ret = rknn_inputs_set(ctx, io_num.n_input, inputs);
    if(ret < 0) {
        printf("rknn_input_set fail! ret=%d\n", ret);
        return -1;
    }

    // run the detect
    ret = rknn_run(ctx, nullptr);
    if(ret < 0) {
        printf("rknn_run fail! ret=%d\n", ret);
        return -1;
    }

    // Get Output
    ret = rknn_outputs_get(ctx, io_num.n_output, outputs, NULL);
    if(ret < 0) {
        printf("rknn_outputs_get fail! ret=%d\n", ret);
        return -1;
    }
    return 1;
}

cv::Mat SEGMENT::post_process_multi()
{
    float* ptr_out = NULL;
    if(2 == io_num.n_output){
        ptr_out = (float*)(outputs[1].buf);
    }else{
        ptr_out = (float*)(outputs[0].buf);
    }
    cv::Mat pred(out_height,out_width,CV_8UC1);
	uchar* uTmpPtr = NULL;
	for(int i=0;i<out_height;i++){
		uTmpPtr = pred.ptr<uchar>(i);
		for(int j=0;j<out_width;j++){
            char pixel = (char)ptr_out[i*out_width+j];
            if(label_en_[pixel-1])
                uTmpPtr[j] = pixel;
            else
                uTmpPtr[j] = 0;
		}
	}
    //cv::resize(pred,pred,cv::Size(in_width,in_height), cv::INTER_NEAREST);
	return pred;
}

cv::Mat SEGMENT::post_process_multi(char *data)
{
    float* ptr_out = NULL;
    if(2 == io_num.n_output){
        ptr_out = (float*)(outputs[1].buf);
    }else{
        ptr_out = (float*)(outputs[0].buf);
    }

    cv::Mat pred(out_height,out_width,CV_8UC1);
    uchar* uTmpPtr = NULL;
    uchar pixel = 0;
    for(int i=0;i<out_height;i++){
        uTmpPtr = pred.ptr<uchar>(i);
        for(int j=0;j<out_width;j++){
            pixel = (int)ptr_out[i*out_width+j];
            if(pixel==2){  //dai gan lajiao qu gan
                float r = (float)data[i*4*out_width*3+j*2*3];
                float b = (float)data[i*4*out_width*3+j*2*3+2];
                if(r/b<2)
                    pixel = 0;
            }

            uTmpPtr[j]=pixel;
        }
    }
    return pred;
}


cv::Mat SEGMENT::post_process_regress()
{
    float* ptr_out = (float*)(outputs[0].buf);
    cv::Mat pred(out_height,out_width,CV_8UC1);
    uchar* uTmpPtr = NULL;
    for(int i=0;i<out_height;i++){
        uTmpPtr = pred.ptr<uchar>(i);
        for(int j=0;j<out_width;j++){
            if(ptr_out[i*out_width+j]>regress_th && label_en_[m_nRegId-1]){
                uTmpPtr[j] = m_nRegId;
            }else{
                uTmpPtr[j] = 0.0;
            }
        }
    }
    //    cv::resize(pred,pred,cv::Size(in_width,in_height), cv::INTER_NEAREST);
    return pred;
}


cv::Mat SEGMENT::post_process()
{
    float* ptr_out = NULL;
    if(2 == io_num.n_output){
        ptr_out = (float*)(outputs[1].buf);
    }else{
        ptr_out = (float*)(outputs[0].buf);
    }
    cv::Mat pred(out_height,out_width,CV_8UC1);
	uchar* uTmpPtr = NULL;
	for(int i=0;i<out_height;i++){
		uTmpPtr = pred.ptr<uchar>(i);
		for(int j=0;j<out_width;j++){
			if(ptr_out[i*out_width+j]>0){
                uTmpPtr[j]=1.0;
            }else{
				uTmpPtr[j]=0.0;
            }
		}
	}
	//cv::resize(pred,pred,cv::Size(in_width,in_height), cv::INTER_NEAREST);
	return pred;
}

cv::Mat SEGMENT::run_post_process(){
    if(multi_flag){
        return post_process_multi();
    }else{
        return post_process();
    }
}


cv::Mat SEGMENT::run_post_process(char *data){
    if(multi_flag){
        return post_process_multi(data);
    }
    else{
        return post_process();
    }
}

//LaJiao
bool SEGMENT::run_post_process_LJ(char *data, uchar *resultPtr, int edageCut)
{
    bool bNeedCut = false;
    float* ptr_out = (float*)(outputs[0].buf);

    cv::Mat pred(out_height, out_width,CV_8UC1);
    cv::Mat pred_extra(out_height, out_width, CV_8UC1);
    uchar* uTmpPtr = NULL;
    uchar* uchar_extra = NULL;

    for(int i=0;i<out_height;i++){
        uTmpPtr = pred.ptr<uchar>(i);
        uchar_extra = pred_extra.ptr<uchar>(i);

        for(int j=0;j<out_width;j++){
            uchar pixel=(uchar)ptr_out[i*out_width+j];
            if((pixel > 0) && (pixel < ARITH_MAX) && label_en_[pixel-1]){
                uTmpPtr[j] = pixel;
                uchar_extra[j] = 0;
                if(pixel==2){//dai gan
                    uTmpPtr[j] = 0;
                    float r = (float)data[i*4*out_width*3+j*2*3];
                    float b = (float)data[i*4*out_width*3+j*2*3+2];
                    if(r/b>2){
                        uchar_extra[j] = pixel;
                        bNeedCut = true;
                    }
                }else if(pixel !=1 ){
                    uTmpPtr[j] = 0;
                    uchar_extra[j] = pixel;
                    bNeedCut = true;
                }
            }else{
                uTmpPtr[j] = 0;
                uchar_extra[j] = 0;
            }
        }
    }

    if(bNeedCut && (edageCut>0)){
        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT,cv::Size(edageCut,edageCut));
        cv::erode(pred_extra, pred_extra, kernel,cv::Point(-1,-1),1);
    }
    pred = pred + pred_extra;

    uTmpPtr = pred.ptr<uchar>(0);
    memcpy(resultPtr, uTmpPtr, out_width*out_height);
    return true;
}


cv::Mat SEGMENT::merge_result(cv::Mat &out_seg, cv::Mat &out_reg, cv::Mat binary){
    vector<vector<Point>> contours;
    vector<Vec4i> hierarchy;
    cv::findContours(out_reg, contours, hierarchy, cv::RETR_TREE, cv::CHAIN_APPROX_SIMPLE, cv::Point(0,0));
    if(contours.size() > 0)
        // cout << "contours.size: " << contours.size() << endl;
        if(contours.size()==0)
            return out_seg;
    vector<vector<Point>> fill_contours;
    for(int i=0; i<contours.size();i++){
        cv::Rect tmp_rect = cv::boundingRect(cv::Mat(contours[i]));
        tmp_rect.x *= 2;
        tmp_rect.y *= 2;
        tmp_rect.width *= 2;
        tmp_rect.height *= 2;

        if((tmp_rect.x + tmp_rect.width) > in_width){
            tmp_rect.width = in_width - tmp_rect.x;
        }

        if((tmp_rect.y + tmp_rect.height) > in_height){
            tmp_rect.height = in_height - tmp_rect.y;
        }

        //cout << "tmp rect X:" << tmp_rect.x << ", y:"<< tmp_rect.y << ", width:"<< tmp_rect.width << ", height:"<< tmp_rect.height << endl;
        //cout << "cv::countNonZero(binary(tmp_rect)): " << cv::countNonZero(binary(tmp_rect)) << "n_point_nums: " << n_point_nums<< endl;
        if(cv::countNonZero(binary(tmp_rect)) <= n_point_nums){
            fill_contours.push_back(contours[i]);
        }
    }
    cv::fillPoly(out_reg, fill_contours, cv::Scalar(0,0), 8, 0);
    cv::Mat out_img = out_seg + out_reg;
    return out_img;
}

cv::Mat SEGMENT::handle_daiGan(cv::Mat &out_seg)
{
    return out_seg;


    uchar* uTmpPtr = NULL;
    uchar* uPtr = NULL;

    for(int i=0;i<out_height;i++){
        uTmpPtr = out_seg.ptr<uchar>(i);
        for(int j=0;j<out_width;j++){
            if(2 == uTmpPtr[j]){
                int nVal = 3;
                int xSt = (j-nVal) > 0 ?(j-nVal):0;
                int xEnd = (j+nVal+1) < out_width ?(j+ nVal+1):out_width;

                int ySt = (i-nVal) > 0 ?(i-nVal):0;
                int yEnd = (i + nVal + 1) < out_height ?(i + nVal + 1):out_height;

                int nCount = 0;
                for(int nn=ySt; nn < yEnd; nn++){
                    uPtr = out_seg.ptr<uchar>(nn);
                    for(int mm=xSt; mm < xEnd; mm++){
                        if(uPtr[mm] == uTmpPtr[j]){
                            nCount++;
                        }
                    }
                    if(nCount > 25)
                        break;
                }
                //cout << " nCount: " <<  i << ", " <<j << ", " << nCount << endl;
                if(nCount < 25){
                    uTmpPtr[j] = 0;
                }
            }
        }
    }

    return out_seg;
}


cv::Mat SEGMENT::result_dilate(cv::Mat &out_seg)
{
    cv::Mat tmp_img = handle_daiGan(out_seg);
    if(m_dilateVal == 0){
        return tmp_img;
    }

    cv::Mat out_img = tmp_img.clone();
    uchar* uTmpPtr = NULL;
    uchar* uPtr = NULL;

    for(int i=0;i<out_height;i++){
        uTmpPtr = tmp_img.ptr<uchar>(i);
        for(int j=0;j<out_width;j++){
            if(uTmpPtr[j] <= 0 || uTmpPtr[j] > ARITH_MAX){
                continue;
            }
            if(m_label_dilate_[uTmpPtr[j] - 1]){
                int nVal = m_dilateVal;
                int xSt = (j-nVal) > 0 ?(j-nVal):0;
                int xEnd = (j+nVal+1) < out_width ?(j+ nVal+1):out_width;

                int ySt = (i-nVal) > 0 ?(i-nVal):0;
                int yEnd = (i + nVal + 1) < out_height ?(i + nVal + 1):out_height;

                for(int nn=ySt; nn < yEnd; nn++){
                    uPtr = out_img.ptr<uchar>(nn);
                    for(int mm=xSt; mm < xEnd; mm++){
                        uPtr[mm] = uTmpPtr[j];
                    }
                }
            }
        }
    }

    return out_img;
}

bool SEGMENT::release_model(){
	// Release
	if(ctx >= 0) {
		rknn_destroy(ctx);
	}
	if(model) {
		free(model);
	}
}

int SEGMENT::getModelType()
{
    return io_num.n_output;
}

int SEGMENT::getInputHeight()
{
    return in_height; 
}


/*
 *设置后处理参数
 *in_regress_th: 回归处理分离系数
 *in_n_point_nums: 传统坏点阈值
 *combinedId: 回归处理标签
 * */
void SEGMENT::changeThreshold(float in_regress_th, int in_n_point_nums, int combinedId){
    regress_th = in_regress_th;
    if(regress_th < 0.1){
        regress_th = 0.1;
    }
    n_point_nums = in_n_point_nums;
    m_nRegId = combinedId;

    cout << "--------set m_nRegId: " << m_nRegId << endl;
    return;
}

void SEGMENT::changeLabelEn(int nIndex, bool label_en)
{
    label_en_[nIndex] = label_en;
}

void SEGMENT::changeLabelDilate(int nIndex, bool bEn, int nVal)
{
    m_label_dilate_[nIndex] = bEn;

    m_dilateVal = nVal;
}
