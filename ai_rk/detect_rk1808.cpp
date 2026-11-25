/****************************************************************************
 *
 *    Copyright (c) 2017 - 2018 by Rockchip Corp.  All rights reserved.
 *
 *****************************************************************************/
#include "detect_rk1808.h"
#include <chrono>
#include <math.h>
using namespace chrono;

#define MAX_CANDIDATE_NUM 12096
float result_buffer[MAX_CANDIDATE_NUM * 7];

static void printRKNNTensor(rknn_tensor_attr *attr) {
    printf("index=%d name=%s n_dims=%d dims=[%d %d %d %d] n_elems=%d size=%d fmt=%d type=%d qnt_type=%d fl=%d zp=%d scale=%f\n",
            attr->index, attr->name, attr->n_dims, attr->dims[3], attr->dims[2], attr->dims[1], attr->dims[0],
            attr->n_elems, attr->size, 0, attr->type, attr->qnt_type, attr->fl, attr->zp, attr->scale);
}

float intersection_area(const Object *a, const Object *b)
{
    float left_ = a->rect.left > b->rect.left ? a->rect.left:b->rect.left;
    float top_ = a->rect.top > b->rect.top ? a->rect.top:b->rect.top;
    float right_ = a->rect.right < b->rect.right ? a->rect.right:b->rect.right;
    float bottom_ = a->rect.bottom < b->rect.bottom ? a->rect.bottom:b->rect.bottom;
    float width = right_ -left_ > 0 ? right_ -left_ : 0;
    float height = bottom_ -top_ > 0 ? bottom_ -top_ : 0;

    return height*width;
}

float rotate_intersection_area(const Object *aObj, const Object *bObj, float threshold_top, float threshold_buttom)
{
    float x1 = (aObj->rect.left + aObj->rect.right) /2;
    float x2 = (bObj->rect.left + bObj->rect.right) /2;
    float y1 = (aObj->rect.top + aObj->rect.bottom) /2;
    float y2 = (bObj->rect.top + bObj->rect.bottom) /2;
    float w1 = aObj->rect.right - aObj->rect.left;
    float w2 = bObj->rect.right - bObj->rect.left;
    float h1 = aObj->rect.bottom - aObj->rect.top;
    float h2 = bObj->rect.bottom - bObj->rect.top;


    float dist = sqrt((pow(x1-x2, 2) + pow(y1-y2, 2)));
    if(dist > threshold_top){
        return 0;
    }else if(dist < threshold_buttom){
        return w1 * h1;
    }

    cv::RotatedRect lRRect = cv::RotatedRect(cv::Point2f(x1, y1),
                                             cv::Size2f(w1, h1),
                                             aObj->rect.angle);

    cv::RotatedRect rRRect = cv::RotatedRect(cv::Point2f(x1, y1),
                                             cv::Size2f(w1, h1),
                                             bObj->rect.angle);
    vector<cv::Point2f> intersectionRegion;
    cv::rotatedRectangleIntersection(lRRect, rRRect, intersectionRegion);
    if(intersectionRegion.empty()){
        return 0.0f;
    }

    float fInterArea = cv::contourArea(intersectionRegion);
    return fInterArea;
}

void qsort_descent_inplace(Object* objects, int left, int right)
{
    int i = left;
    int j = right;
    float p = objects[(left + right) / 2].prob;

    while (i <= j)
    {
        while (objects[i].prob > p)
            i++;

        while (objects[j].prob < p)
            j--;

        if (i <= j)
        {
            // swap
            std::swap(objects[i], objects[j]);

            i++;
            j--;
        }
    }

    if (left < j) qsort_descent_inplace(objects, left, j);
    if (i < right) qsort_descent_inplace(objects, i, right);
}

void qsort_descent_inplace(Object* objects, int size)
{
    if (size == 0)
        return;
    qsort_descent_inplace(objects, 0, size - 1);
}

int nms_sorted_bboxes(Object * objects, int obj_num, int *picked, float nms_threshold, int angle_num, float threshold_top, float threshold_buttom)
{
    const int n = obj_num;

    std::vector<float> areas(n);
    for (int i = 0; i < n; i++)
    {
        areas[i] = (objects[i].rect.bottom - objects[i].rect.top) * (objects[i].rect.right - objects[i].rect.left);
    }

    int picked_size = 0;
    for (int i = 0; i < n; i++)
    {
        const Object a = objects[i];

        int keep = 1;
        for (int j = 0; j < picked_size; j++){
            const Object b = objects[picked[j]];

            // intersection over union
            float inter_area;
            if(0 == angle_num){
                inter_area = intersection_area(&a, &b);
            }else{
                inter_area = rotate_intersection_area(&a, &b, threshold_top, threshold_buttom);
            }


            float union_area = areas[i] + areas[picked[j]] - inter_area;
            if (inter_area / union_area > nms_threshold){
                keep = 0;
                break;
            }
        }

        if (keep) {
            picked[picked_size++] = i;
        }
    }
    return picked_size;
}

bool DETECT::init_model(const char *model_path, int angle_num){
    //  init width/height/Classes of input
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
        input_width = in_attr->dims[0];
        input_height = in_attr->dims[1];
    }
    printf("output tensors:\n");
    rknn_tensor_attr output_attrs[io_num.n_output];
    memset(output_attrs, 0, sizeof(output_attrs));

    angle_num_ = angle_num;
    for (int i = 0; i < io_num.n_output; i++) {
        output_attrs[i].index = i;
        ret = rknn_query(ctx, RKNN_QUERY_OUTPUT_ATTR, &(output_attrs[i]), sizeof(rknn_tensor_attr));
        if (ret != RKNN_SUCC) {
            printf("rknn_query fail! ret=%d\n", ret);
            return false;
        }
        printRKNNTensor(&(output_attrs[i]));
        rknn_tensor_attr *out_attr = &(output_attrs[i]);
        detect_category = out_attr->dims[0] - 5 - angle_num_;
    }
    if(detect_category < 1){
        detect_category = 1;
    }
    cout << "detect_category: " << detect_category << ", angle_num_: " << angle_num_ << endl;

    // Set Input Data property
    memset(inputs, 0, sizeof(inputs));
    inputs[0].index = 0;
    inputs[0].type = RKNN_TENSOR_UINT8;
    inputs[0].fmt = RKNN_TENSOR_NHWC;
    inputs[0].size = input_width*input_height*input_channels;
    inputs[0].pass_through=0;// 1 :no preprocess

    // Set Output Data property
    memset(outputs, 0, sizeof(outputs));
    for (int i = 0; i<io_num.n_output; i++) {
        outputs[i].want_float = false;
        outputs[i].is_prealloc = false;
    }

    //  quantification param
    for (int i = 0; i < io_num.n_output; ++i){
        out_scales.push_back(output_attrs[i].scale);
        out_zps.push_back(output_attrs[i].zp);
    }
    return true;
}

int DETECT::detect_model(cv::Mat img){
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

int DETECT::detect_model(char* data){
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

int DETECT::post_process(std::vector<BBox>& detect_outputs)
{
    Object *allcandidates = (Object*) malloc(MAX_BOX * sizeof(Object));

    int num_candida = 0;
    float stride[3] = { 8.0, 16.0, 32.0 };
    float ratioh = 1.0;
    float ratiow = 1.0;
    int n = 0, q = 0, i = 0, j = 0;
    int nout =5+detect_category;
    for (n = 0; n < 3; n++)
    {
        uint8_t *input=NULL;
        if(n==0)
            input=(uint8_t*)(outputs[0].buf);
        if(n==1)
            input=(uint8_t*)(outputs[1].buf);
        if(n==2)
            input=(uint8_t*)(outputs[2].buf);
        int row_ind = 0;
        int num_grid_x = (int)(input_width / stride[n]);
        int num_grid_y = (int)(input_height / stride[n]);
        uint32_t zp = out_zps[n];
        float scale = out_scales[n];
        //cout<<zp<<"  zp  "<<scale<<endl;
        float thres = unsigmoid(confThreshold);
        uint8_t thres_u8 = qnt_f32_to_affine(thres, zp, scale);
        for (q = 0; q < 3; q++)
        {
            const float anchor_w = anchors[n][q * 2];
            const float anchor_h = anchors[n][q * 2 + 1];
            for (i = 0; i < num_grid_y; i++)
            {
                //#pragma omp parallel for
                for (j = 0; j < num_grid_x; j++)
                {
                    if(num_candida>=MAX_BOX){
                        break;
                    }
                    uint8_t* pdata = input + row_ind * nout;
                    if (pdata[4] > thres_u8)
                    {
                        float boxScore = sigmoid_x(deqnt_affine_to_f32(pdata[4], zp, scale));
                        int seq_maxscore = std::max_element(&pdata[5], &pdata[5] + detect_category) -&pdata[5];
                        float maxscore = sigmoid_x(deqnt_affine_to_f32(pdata[5 +seq_maxscore], zp, scale));
                        boxScore = boxScore*maxscore;
                        if(boxScore>objThreshold[seq_maxscore]){
                            float cx = (sigmoid_x(deqnt_affine_to_f32(pdata[0], zp, scale)) * 2.f - 0.5f + j) * stride[n];  ///cx
                            float cy = (sigmoid_x(deqnt_affine_to_f32(pdata[1], zp, scale)) * 2.f - 0.5f + i) * stride[n];   ///cy
                            float w = powf(sigmoid_x(deqnt_affine_to_f32(pdata[2], zp, scale)) * 2.f, 2.f) * anchor_w;   ///w
                            float h = powf(sigmoid_x(deqnt_affine_to_f32(pdata[3], zp, scale)) * 2.f, 2.f) * anchor_h;  ///h
                            int left = (cx - 0.5*w)*ratiow;
                            int top = (cy - 0.5*h)*ratioh;   ///
                            allcandidates[num_candida].rect.left =  left;
                            allcandidates[num_candida].rect.top =  top;
                            allcandidates[num_candida].rect.right =  left + w;
                            allcandidates[num_candida].rect.bottom =  top + h;
                            allcandidates[num_candida].prob = boxScore;
                            allcandidates[num_candida].label = seq_maxscore;
                            num_candida++;
                        }
                    }
                    j++;
                    row_ind++;
                    row_ind++;
                }
            }
        }
    }
    rknn_outputs_release(ctx, 3, outputs);
    if (num_candida == 0){
        return 0;
    }
    int out_num = 0;

    qsort_descent_inplace(allcandidates, num_candida);
    Object *cla_candidates = (Object*) malloc(num_candida * sizeof(Object));
    for (int cla = 0; cla < detect_category; cla++) {
        int cla_candidate_num = 0;
        for (int i = 0; i < num_candida; i++){
            if(allcandidates[i].label == cla){
                cla_candidates[cla_candidate_num++] = allcandidates[i];
            }
        }
        if(cla_candidate_num == 0)
            continue;
        int picked[MAX_BOX];
        memset(picked, -1, MAX_BOX);
        int picked_size = nms_sorted_bboxes(cla_candidates, cla_candidate_num, picked, NMS_THRESH);
        for (int j = 0; j < picked_size; j++)
        {
            int z = picked[j];
            if(z < 0)
                printf("post_process_nms_error\n");
            BBox bbox;
            bbox.x1 = max((int)cla_candidates[z].rect.left,0);
            bbox.y1 = max((int)cla_candidates[z].rect.top,0);
            bbox.x2 = min((int)cla_candidates[z].rect.right,input_width-1);
            bbox.y2= min((int)cla_candidates[z].rect.bottom,input_height-1);
            bbox.prob = cla_candidates[z].prob;
            bbox.label = cla_candidates[z].label;
            bbox.angle = 0;
            detect_outputs.push_back(bbox);
            out_num++;
        }
    }
    free(cla_candidates);
    free(allcandidates);
    return out_num;
}

int DETECT::post_process_rotate(std::vector<BBox>& detect_outputs)
{
    //three result
    float* boxes = &result_buffer[0];
    int* box_class = (int*)&result_buffer[MAX_CANDIDATE_NUM * 4];
    float* box_score = &result_buffer[MAX_CANDIDATE_NUM * 5];
    int* box_angle = (int*)&result_buffer[MAX_CANDIDATE_NUM * 6];

    int num_candida = 0;
    float stride[3] = { 8.0, 16.0, 32.0 };
    float ratioh = 1.0;
    float ratiow = 1.0;
    int n = 0, q = 0, i = 0, j = 0;
    int nout =5 + detect_category + angle_num_;  //! (5+n)中5对应cx、cy、w、h、cons，n为类别数，对应各类别的cons
    for (n = 0; n < 3; n++)       //! 对应3个降采样图像的输出
    {
        uint8_t *input=NULL;
        if(n==0)
            input=(uint8_t*)(outputs[0].buf);
        if(n==1)
            input=(uint8_t*)(outputs[1].buf);
        if(n==2)
            input=(uint8_t*)(outputs[2].buf);

        int row_ind = 0;
        int num_grid_x = (int)(input_width / stride[n]);   //! 降采样后图像宽
        int num_grid_y = (int)(input_height / stride[n]);  //! 降采样后图像高
        uint32_t zp = out_zps[n];
        float scale = out_scales[n];
        //cout<<zp<<"  zp  "<<scale<<endl;
        float thres = unsigmoid(confThreshold);   //! 阈值
        uint8_t thres_u8 = qnt_f32_to_affine(thres, zp, scale);  //! 阈值量化
        for (q = 0; q < 3; q++){  //! 对应3个anchor框的输出
            const float anchor_w = anchors[n][q * 2];      //! anchor框宽度放大倍数
            const float anchor_h = anchors[n][q * 2 + 1];  //! anchor框高度放大倍数
            for (i = 0; i < num_grid_y; i++){
                //#pragma omp parallel for
                for (j = 0; j < num_grid_x; j++){
                    uint8_t* pdata = input + row_ind * nout; //! 取降采样图像中每个像素点的卷积输出

                    if (pdata[4] > thres_u8){  //! 框的cons大于设定阈值
                        int seq_maxscore = std::max_element(&pdata[5], &pdata[5] + detect_category) -&pdata[5];  //! 分值最高类别的索引
                        float maxscore = sigmoid_x(deqnt_affine_to_f32(pdata[5 +seq_maxscore], zp, scale));  //! 分值最高类别的cons
                        float boxScore = sigmoid_x(deqnt_affine_to_f32(pdata[4], zp, scale))*maxscore;       //! 框最终cons=框cons*类别cons
                        if(boxScore>objThreshold[seq_maxscore]){
                            float cx = (sigmoid_x(deqnt_affine_to_f32(pdata[0], zp, scale)) * 2.f - 0.5f + j) * stride[n];  ///cx
                            float cy = (sigmoid_x(deqnt_affine_to_f32(pdata[1], zp, scale)) * 2.f - 0.5f + i) * stride[n];   ///cy
                            float w = powf(sigmoid_x(deqnt_affine_to_f32(pdata[2], zp, scale)) * 2.f, 2.f) * anchor_w;   ///w
                            float h = powf(sigmoid_x(deqnt_affine_to_f32(pdata[3], zp, scale)) * 2.f, 2.f) * anchor_h;  ///h
                            int left = (cx - 0.5*w)*ratiow;
                            int top = (cy - 0.5*h)*ratioh;
                            boxes[num_candida*4 +0] = left;  //! 求取还原到原图上的左上点和宽高
                            boxes[num_candida*4 +1] = top;
                            boxes[num_candida*4 +2] = (int)(w*ratiow);
                            boxes[num_candida*4 +3] = (int)(h*ratioh);
                            box_class[num_candida] = seq_maxscore;  //! 有效框类别
                            box_score[num_candida] = boxScore;  //! 有效框得分

                            int boxAngle = std::max_element(&pdata[5] + detect_category, &pdata[5] + detect_category + angle_num_)
                                    - &pdata[5] - detect_category;
                            if(0 == angle_num_){
                                box_angle[num_candida] = 0;
                            }else{
                                box_angle[num_candida] = boxAngle * (180 / angle_num_) - 90;
                            }
                            num_candida++;  //! 有效框数量
                        }
                    }
                    row_ind++;
                }
            }
        }
    }

    rknn_outputs_release(ctx, 3, outputs);

    if (num_candida == 0){
        return 0;
    }
    if(num_candida > MAX_BOX){  //! 设置最多有效框数量
        num_candida = MAX_BOX;
    }

    //! 检测框信息重新赋值至Object
    int out_num = 0;
    Object *allcandidates = (Object*) malloc(num_candida * sizeof(Object));
    for (int i = 0; i < num_candida; i++){
        allcandidates[i].rect.left =  boxes[4*i +0];
        allcandidates[i].rect.top =  boxes[4*i +1];
        allcandidates[i].rect.right =  allcandidates[i].rect.left +boxes[4*i +2];
        allcandidates[i].rect.bottom =  allcandidates[i].rect.top +boxes[4*i +3];
        allcandidates[i].rect.angle = box_angle[i];
        allcandidates[i].prob = box_score[i];
        allcandidates[i].label = box_class[i];
    }

    qsort_descent_inplace(allcandidates, num_candida);  //! 根据cons进行检测框排序
    Object *cla_candidates = (Object*) malloc(num_candida * sizeof(Object));
    for (int cla = 0; cla < detect_category; cla++) {
        int cla_candidate_num = 0;
        for (int i = 0; i < num_candida; i++){
            if(allcandidates[i].label == cla){
                cla_candidates[cla_candidate_num++] = allcandidates[i];
            }
        }
        if(cla_candidate_num == 0){
            continue;
        }
        int picked[MAX_BOX];
        memset(picked, -1, MAX_BOX);
        int picked_size = nms_sorted_bboxes(cla_candidates, cla_candidate_num, picked, NMS_THRESH,
                                            angle_num_, roi_threshold_top, roi_threshold_buttom);
        for (int j = 0; j < picked_size; j++){
            int z = picked[j];
            if(z < 0){
                printf("post_process_nms_error\n");
            }
            BBox bbox;
            bbox.x1 = cla_candidates[z].rect.left;
            bbox.y1 = cla_candidates[z].rect.top;
            bbox.x2 = cla_candidates[z].rect.right;
            bbox.y2= cla_candidates[z].rect.bottom;
            bbox.angle = cla_candidates[z].rect.angle;
            bbox.prob = cla_candidates[z].prob;
            bbox.label = cla_candidates[z].label;
            detect_outputs.push_back(bbox);
            out_num++;
        }
    }

    free(cla_candidates);
    free(allcandidates);
    return out_num;
}


std::vector<BBox> DETECT::merge_result(std::vector<BBox>& detect_outputs, cv::Mat binary_img)
{
    if(detect_outputs.size()==0 || select_idx==-1)
        return detect_outputs;
    std::vector<BBox> merge_results;
    merge_results.clear();
    for(auto iter:detect_outputs){
        //cout << "iter.label: " << iter.label  << endl ;
        if(iter.label==select_idx){
            if(is_bad(iter, binary_img, n_point_nums)){
                merge_results.push_back(iter);
            }
        }else{
            merge_results.push_back(iter);
        }
    }
    return merge_results;
}


bool DETECT::is_bad(BBox box, cv::Mat& mImg,int nPointNum)
{
    int x1 = box.x1;
    int y1 = box.y1;
    int x2 = box.x2;
    int y2 = box.y2;
    //cout << "NonZero count: " << cv::countNonZero(mImg(cv::Range(y1,y2),cv::Range(x1,x2))) << "    nPointNuma:" <<  nPointNum << endl ;

    if(cv::countNonZero(mImg(cv::Range(y1,y2),cv::Range(x1,x2)))>nPointNum)
    {
        return true;
    }
    return false;
}

bool DETECT::release_model(){
    // Release
    if(ctx >= 0) {
        rknn_destroy(ctx);
    }
    if(model) {
        free(model);
    }
}

int DETECT::getModelType()
{
    return io_num.n_output;
}

int DETECT::getInputHeight() const
{
    return this->input_height;
}

void DETECT::changeThreshold(float *threshold_prob, int in_select_idx, int in_n_point_nums)
{
    //  tradition parameter changed
    select_idx = in_select_idx;
    n_point_nums = in_n_point_nums;

    cout << "select_idx: " << select_idx <<endl ;
    cout << "n_point_nums: " << n_point_nums <<endl;

    //  NMS parameter changed
    memcpy((void *) objThreshold, (void *) threshold_prob, sizeof(float) * MAX_LABELS);
    float fMinScore=1.0;
    int categoryCount = (detect_category > MAX_LABELS) ? MAX_LABELS : detect_category;
    for (int i = 0; i < categoryCount; i++){
        if (fMinScore>objThreshold[i]){
            fMinScore = objThreshold[i];
        }
        cout << "objThreshold[" << i << "]: " << objThreshold[i] <<endl ;
    }
    confThreshold = fMinScore;
    if (confThreshold<0.1) confThreshold = 0.1;//默认值

    cout << "confThreshold: " << confThreshold <<endl;
}

