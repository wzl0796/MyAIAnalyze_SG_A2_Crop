#ifndef MYPROCESS_H
#define MYPROCESS_H

#include <QObject>
#include <QUdpSocket>
#include <QVector>
#include <QDir>
#include "myparams.h"
#include "myflow.h"

#include "ai_quectel/inf/mFVKB_bottle.h"
#include "ai_quectel/inf/mFVKB_utils.h"

#ifdef NVIDIA
#include "ai/class_detector.h"

#elif defined BITMAIN
#include <opencv2/opencv.hpp>
#include "ai_bt/model_detect.hpp"
#include "ai_bt/model.hpp"
#include "ai_bt/utils.hpp"

#elif defined ROCKCHIP
#include "ai_rk/detect_rk1808.h"
#include "ai_rk/segment_rk1808.h"
#elif defined QUECTEL
#include "ai_quectel/AI.h"
#include "ai_quectel/AIAgent.h"
#include <sys/time.h>
#endif

#define EJ_SIZE_ROW     8   //! 单个相机单行喷阀数据大小
#define EJ_NUM          60  //! 单个相机对应喷阀数
#define OVERLAP_RATIO_CUR 60
#define OVERLAP_RATIO     75
#define BORDER_THRESHOLD  2
#define MIN_RECT_AREA     800

#define CMD_EJ_DATA     0x6001
#define CMD_RES_DATA    0x6003
#define CMD_SIM_DATA    0x6002

/*!
 * \enum 枚举剔除与或关系
 */
enum{
    EJECT_AND_1 = 0,
    EJECT_AND_2,
    EJECT_OR,
    EJECT_TYPE
};

enum{
    Nvidia,
    Bitmain,
    Rockchip,
    SG
};

/*!
 * \brief 数据处理类
 */
class MyProcess : public QObject
{
    Q_OBJECT
public:
    /** \enum 枚举喷阀数据异常情况 */
    enum {
        EJ_NOT_FOUND = -1,    /*! 未找到喷嘴 */
        EJ_BEGIN_OUT = -2,    /*! 起始越界 */
        EJ_END_OUT = -3       /*! 终止越界 */
    };
    
    /*!模型类别  */
    enum {
        MODEL_SEGMENT = 1,    /*! 分割模型  */
        MODEL_DETECTED = 3    /*! 检测模型  */
    };

    enum{
        VARIETY_MODEL_NNN = 0, /*! 稻谷品种NNN模型 */
        VARIETY_MODEL_RGN,     /*! 稻谷品种RGN模型 */
    };

    explicit MyProcess(QObject *parent = nullptr);
    ~MyProcess();

#ifdef Q_OS_UNIX
    void arrayToMat(const char* pImg, int nImgRow, int nImgCol, int nChannels, cv::Mat& outImg);    /*! char*转Mat */
#endif
    QVector<QRect > getRect(int nCamId) {return m_vRect[nCamId];}   /*! 获取物料框 */
    QVector<struMaterial > getMaterial(int nCamId) {return m_vMaterial[nCamId];}    /*! 获取物料标签 */

signals:
    void sigProcessFinished(int);       /*! 信号：数据处理完成 */
    void sigSendUsbData(char*, int);    /*! 信号：通过USB发送数据 */

public slots:
    void sltStartProcess(int nRow);     /*! 槽：数据处理 */
    void sltInitSocket(void);           /*! 槽：初始化Socket */
    void sltResetPxOfEj(void);          /*! 槽：重置喷阀对应像元 */
    void sltResetModel(short index);    /*! 槽：重置模型 */
    void sltDelModel(short index);      /*! 槽：删除模型 */
    void sltResetThreshold(void);       /*! 槽：重置阈值 */
    void sltStartImage();               /*! 槽：跑图片 */
    void sltSimulate();                 /*! 槽：仿真 */

private:
    void _init(void);           /*! 深度算法初始化 */
    void _initQuectel(void);    /*! 初始化-Quectel*/
    void _initInfra(void);      /*! 初始化-Infra*/
    void _clearRect(void);      /*! 清空物料框 */

#ifdef Q_OS_UNIX
    void _inferQuectel(int, Mat &img, Mat &infra_img);  /*! 推理-Quectel */
    void _inferRice(int, Mat &img, Mat &infra_img);     /*! 推理-大米 */
    void _inferBrown(int, Mat &img, Mat &infra_img);    /*! 推理-糙米 */
    void _inferMill(int, Mat &img, Mat &infra_img);     /*! 推理-碾米 */
    void _inferPaddy(int, Mat &img, Mat &infra_img);    /*! 推理-稻谷 */
    void _inferDemesticPaddy(int, Mat &img, Mat &infra_img);   /*! 推理-稻谷(角山) */
//    void _inferPlastic(int, Mat &img, Mat &infra_img);     /*! 推理-大米物料下塑料粒子模式 */

#endif
    void _runTestQuectel(void);             /*! 运行测试程序-Quectel */
    void _simulate(int);                    /*! 仿真 */
    void _sendRicePicData(int nPicId, structAlgRetRice &sAlgRetRice); /*! 发送大米识别信息 */
    void _sendPicData(int nPicId, structAlgRet &sAlgRetRice);         /*! 发送糙米/稻谷识别信息 */
    void _sendMillData(int nPicId, structAlgRet &sAlgRetRice);        /*! 发送毛米识别信息 */
    void _sendDemesticPaddyData(int nPicId, structAlgRet &sAlgRetRice);    /*! 发送国内稻谷识别信息 */
    void _clearStatisticTime(void);         /*! 清空耗时统计 */
    void _statisticTime(void);              /*! 统计耗时 */
    void _sendUdpUsbData(QByteArray &pkt);  /*! 发送识别结果数据 */
    void _preparePixData(int, QList<strPixel> &, QString key);
    void _prepareSaveFPGABadData();
    int _prepareSaveRawData();
    bool _prepareSaveLabelData();
    int _saveLabelDrawResult();

    template<typename T>
    QVector<struMaterial> transferResultToCommon(std::vector<T> arg1, int platform);
    QVector<struMaterial> rmRepeatMaterial(QVector<struMaterial> args);
    bool isRepeatMaterial(const struMaterial &rect1, const struMaterial &rect2, int ratio);

    inline bool isRectAndEmpty() {
        for (int i = 0; i < ARITH_MAX; i++) {
            if (gParams.bArithAnd[i]) {
                return false;
            }
        }
        return true;
    }
private:
#ifdef NVIDIA
    std::vector<cv::Mat> m_vMat;
    Detector *m_detector=nullptr;
#elif defined BITMAIN
    std::vector<cv::Mat> m_vMat;
    float *m_fThreshold;
    MODEL_DETECT *m_model_detect=nullptr;
    MODEL *m_model=nullptr;
    std::vector<cv::Mat>  m_vSegments;
#elif defined ROCKCHIP
    DETECT m_detect;
    std::vector<char* > m_vData;
    SEGMENT m_segment;
    std::vector<cv::Mat>  m_vSegments;
    float *m_fThreshold;
#elif defined QUECTEL
    std::vector<char*> m_vData;
    std::vector<uchar*> m_vDataOut;
    uchar *m_pTestPngData;
    //MySNPE *m_quectel;
    AI_Agent *m_quectel[MODEL_SUM];
    Infra *m_InfraReg;
#endif

    QUdpSocket *m_socket;
    QVector<QRect > m_vRect[MAX_CAM];
    QVector<struMaterial > m_vMaterial[MAX_CAM];
    QVector<QRect > m_vRectSave[MAX_CAM];
    QVector<QRect > m_vRectAnd[MAX_CAM][ARITH_MAX];

    QVector<struMaterial> resultTransfer;

    struct sMaterial{
        QVector<struMaterial> vCur;     //! material frame of current image
        QVector<struMaterial> vPre;     //! material frame location of last image
        QVector<struMaterial> vNext;     //! material frame location of next image
    };
    sMaterial m_sMat[MAX_CAM];

    uint m_nRow;
    int  m_pEjBegin[MAX_CAM][EJ_NUM];
    int  m_pEjEnd[MAX_CAM][EJ_NUM];

    char *m_pData;
    bool  m_bIsFirstImg;

    int nTotal = 0;
    float fTimePreTotal = 0.0;
    float fTimeInferTotal = 0.0;
    float fTimeEjectTotal = 0.0;

    int  m_nVarietyModel;
};

#endif // MYPROCESS_H
