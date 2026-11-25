#include "chaguo_cp.h"

void CP::ChaGuo::updateBufferBox(std::vector<BBox>& vecBoxes, int model_input_height, int new_rows, int cross_rows) {
    //  模型行数img_height， 新图像行数new_rows， 重叠行数cross_rows
    if(vecBoxes.size()==0)
        return;

    int nStartRows = model_input_height - new_rows - cross_rows;
    int nEndRows = model_input_height - cross_rows;

    for(int i=vecBoxes.size()-1; i>=0; i--){
        BBox box = vecBoxes[i];

        int y1 = std::max(box.cy - box.bh / 2, 0);
        int y2 = std::min(box.cy + box.bh / 2, model_input_height-1);

        int min_y = std::max(nStartRows, y1);
        int max_y = std::min(nEndRows, y2);

        if(min_y>=max_y){
            vecBoxes.erase(vecBoxes.begin() + i);
        }
        else{
            vecBoxes[i].cy = int((max_y + min_y)/2) - nStartRows;
            vecBoxes[i].bh = max_y - min_y;
        }
    }
}

void CP::ChaGuo::updateSegRegMat(cv::Mat &segMat, cv::Mat &regMat, int outHeight, int newRows, int crossRows, int sampleRate) {
    //  模型输出行数outHeight， 新图像行数newRows， 重叠行数crossRows
    int outNewRows = newRows/sampleRate;
    int outCrossRows = crossRows/sampleRate;

    int nStartRows = outHeight - outNewRows - outCrossRows;
    int nEndRows = outHeight - outCrossRows;

    //  下重叠行置零
    cv::Rect crossRect(0, nEndRows, 512, outCrossRows);
    cv::Mat crossMat = segMat(crossRect);
    crossMat.setTo(cv::Scalar(0,0,0));
    crossMat = regMat(crossRect);
    crossMat.setTo(cv::Scalar(0,0,0));

    //  取出图对应结果
    cv::Rect outRect(0, nStartRows, 512, outHeight-nStartRows);
    segMat = segMat(outRect);
    regMat = regMat(outRect);

}