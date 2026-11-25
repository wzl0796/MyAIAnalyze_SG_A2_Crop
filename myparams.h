#ifndef MYPARAMS_H
#define MYPARAMS_H

#include <QCoreApplication>
#include <QString>
#include <QSettings>
#include <QRect>
#include <QTime>
#include <QVector>
#include <QTextStream>
#include <chrono>

#include <opencv2/opencv.hpp>
using namespace cv;

using namespace std::chrono;


//#define BITMAIN
#define Q_OS_UNIX
#define QUECTEL
//#define DEBUG
//#define RS_SG
//#define TD_SG
#define SAVE_FPGA_BAD_POINT 0

#define USB_TRANSFER

#ifndef USB_TRANSFER
#define UDP_TRANSFER
#endif

/*!
 * \enum 枚举颜色类型
 */
enum {
    COLOR_R = 0,         /*! R */
    COLOR_G,             /*! G */
    COLOR_B,             /*! B */
    COLOR_N,             /*! 红外 */
    INFRA_TYPE           /*! 类型 */
};

#define MAX_CAM         3       //! 最大相机个数
#define IMG_PIXEL       128     //! 图像横向分辨率
#define IMG_ROW         128     //! 最大行数
#define IMG_PIXEL_256   256     //! 图像横向分辨率
#define IMG_ROW_256     256     //! 图像行数
#define IMG_ROW_BYTES   (IMG_PIXEL*INFRA_TYPE)  //! 每行图像数据的字节数
#define SINGLE_IMG_SIZE (IMG_ROW_256 * IMG_PIXEL_256 * INFRA_TYPE)    //! 最大单个图片尺寸

#define TOTAL_IMG_SIZE  (MAX_CAM * IMG_ROW_256 * IMG_PIXEL_256 * MAX_CAM)  //! 最大合并后图像尺寸
#define SINGLE_IMG_SIZE_MAX (IMG_ROW_256 * IMG_PIXEL_256 * INFRA_TYPE)    //! 最大单个图片尺寸
#define USB_ROWS_PER_PACKAGE 4
#define BUFFER_SIZE     500

#define IP_DST          "192.168.1.1"   //! 目的端IP
#define PORT_NUM        4       //! 数据采集端口数量
#define PORT_DATA       4096    //! 数据采集起始端口号
#define PORT_CMD        5000    //! 命令端口号
#define PORT_EJ_DATA    5001    //! 喷阀数据端口号

#ifdef NVIDIA
#define HOME            "/home/meyer/"
#elif defined BITMAIN
#define HOME            "/home/linaro/"
#elif defined QUECTEL
#include "ai_quectel/AI.h"
#define HOME            "/data/"
#define APP_DIR         "/data/local/tmp/lmeyer/"
#else
#define HOME            "/userdata/"
#endif

#define CNF_DIR         HOME "cnf/"
#define CNF_FILE        CNF_DIR "cnf.ini"
#define LOG_FILE        CNF_DIR "log.txt"
#define ADDR_FILE       CNF_DIR "cnf.addr"
#define IMG_FILE        HOME "images.zip"
#define IMG_DIR         HOME "images/"
#define BACKUPS_DIR     HOME "backups/"
#define IMG_TMP_FILE    HOME "zi*"

#define MAX_NAME        60
#define MAX_NAME_2      30   //标签名长度
#define MAX_MODEL       20
#define PRINT_TIME      0

extern int SystemCmd(const char *cmd);

enum{
    SOC_MACHINE_K3 = 0,
    SOC_MACHINE_K2
};

/*!
 * \enum 枚举相机索引
 */
enum {
    CAM_1 = 0,
    CAM_2,
    CAM_3,
    CAM_4
};

/*!
 * \enum 背景颜色类型
 */
enum {
    BG_COLOR_BLACK = 0,
    BG_COLOR_RED   = 1,
    BG_COLOR_GREEN = 2,
    BG_COLOR_BLUE  = 4,
    BG_COLOR_YELLOW= 3,
    BG_COLOR_QING  = 6,
    BG_COLOR_PURPLE= 5,
    BG_COLOR_WHITE = 7
};

/*!
 * \enum 枚举模块类型
 */
enum {
    MODULE_CAM = 0x02,
    MODULE_SOC = 0x07,
    MODULE_TRANSFER_BOARD = 0x0A
};

/*!
 * \enum 枚举图像数据包格式
 */
enum {
    PKT_IMG_HEADER_1 = 0,
    PKT_IMG_HEADER_2,
    PKT_IMG_HEADER_3,
    PKT_IMG_HEADER_4,
    PKT_IMG_MODULE_TYPE,
    PKT_IMG_MODULE_ADDR,
    PKT_IMG_DATA_LEN_1,
    PKT_IMG_DATA_LEN_2,
    PKT_IMG_ROW_NUM_1,
    PKT_IMG_ROW_NUM_2,
    PKT_IMG_ROW_NUM_3,
    PKT_IMG_ROW_NUM_4,
    PKT_IMG_DATA_1
};

/*!
 * \enum 枚举命令数据包格式
 */
enum {
    PKT_CMD_HEADER_1 = 0,
    PKT_CMD_HEADER_2,
    PKT_CMD_MODULE_TYPE = 4,
    PKT_CMD_MODULE_ADDR,
    PKT_CMD_CODE_1 = 6,
    PKT_CMD_CODE_2,
    PKT_CMD_SERIAL_NUM,
    PKT_CMD_DATA_1 = 9,
    PKT_CMD_DATA_2,
    PKT_CMD_DATA_3,
    PKT_CMD_DATA_4,
    PKT_CMD_DATA_5,
    PKT_CMD_DATA_6,
    PKT_CMD_DATA_7,
    PKT_CMD_DATA_8,
    PKT_CMD_DATA_9,
    PKT_CMD_DATA_10,
    PKT_CMD_DATA_11,
    PKT_CMD_DATA_12,
    PKT_CMD_DATA_13,
    PKT_CMD_DATA_14,
    PKT_CMD_DATA_15,
    PKT_CMD_DATA_16,
    PKT_CMD_DATA_17,
    PKT_CMD_DATA_18,
    PKT_CMD_DATA_19,
    PKT_CMD_DATA_20,
    PKT_CMD_DATA_21,
    PKT_CMD_LEN = 44
};

/*!
 * \enum 枚举升级数据包格式
 */
enum {
    PKT_UPGRADE_HEADER_1 = 0,
    PKT_UPGRADE_HEADER_2,
    PKT_UPGRADE_MODULE_TYPE = 4,
    PKT_UPGRADE_CODE_1 = 6,
    PKT_UPGRADE_CODE_2,
    PKT_UPGRADE_INDEX_1,
    PKT_UPGRADE_INDEX_2,
    PKT_UPGRADE_DATA_1,
    PKT_UPGRADE_DATA_LEN_1 = 1034,
    PKT_UPGRADE_DATA_LEN_2,
    PKT_UPGRADE_LEN_USB = 1038,
    PKT_UPGRADE_LEN = 61488
};

/*!
 * \enum 枚举开关状态
 */
enum {
    OFF = 0,    /*! 关 */
    ON          /*! 开 */
};

/*!
 * \enum 枚举算法数量
 */
enum {
    ARITH_MIN = 0,
    ARITH_SPLIT = 15,    /*! 协议分割 */
    ARITH_MAX = 30
};

/*!
 * \enum 枚举保存图像类型
 */
enum {
    SAVE_NONE = 0,  /*! 不保存 */
    SAVE_RAW,       /*! 原始图像 */
    SAVE_LABEL,     /*! 标记图像 */
    SAVE_STATISTICS, /*! */
    SAVE_TYPE       /*! 图像类型 */
};

/*!
 * \enum 枚举物料类别
 */
enum {
    MATERIAL_RICE = 0,    /*! 大米 */
    MATERIAL_WHEAT,       /*! 小麦 */
//    MATERIAL_SORGHUM,     /*! 高粱 */
    MATERIAL_STICKY,      /*! 糯米 */
    MATERIAL_PADDY,       /*! 稻谷 */
    MATERIAL_BROWN,       /*! 糙米 */
    MATERIAL_RED,         /*! 红米 */
    MATERIAL_PURPLE,      /*! 紫米 */
    MATERIAL_STEAM_RICE,  /*! 蒸谷米 */
    MATERIAL_THAI_RICE,   /*! 泰国白米 */
    MATERIAL_HOMMALI_RICE, /*! 泰国茉莉香 */
    MATERIAL_THAI_FRAGRANT_RICE, /*! 泰国香米 */
    MATERIAL_THAI_PARBOILED_RICE, /*! 泰国蒸谷米 */
    MATERIAL_THAI_CARGO_RICE,  /*! 泰国糙米 */
    MATERIAL_THAI_PADDY,       /*! 泰国稻谷 */
    MATERIAL_NUM
};

/*!
 * \enum 枚举场所类别
 */
enum SCENE_TYPE{
    SCENE_SAMPLE = 0,       /*! 扦样室 */
    SCENE_SORT,             /*! 产线 */
    SCENE_ANALYSIS,         /*! 化验室 */
    SCENE_NUM = 3
};

/*!
 * \enum 产线细分类
 */
enum {
    SCENE_SORT_HULL     = 0,   /*! 砻谷段 */
    SCENE_SORT_MILL     = 1,   /*! 碾米段 */
    SCENE_SORT_PRESCREE = 2,   /*! 初筛段*/
    SCENE_SORT_POLISH   = 3,   /*! 抛光段 */
    SCENE_SORT_SORT     = 4,   /*! 色选段 */
    SCENE_SORT_RESCREEN = 5,   /*! 二筛段 */
    SCENE_SORT_PACKET   = 6    /*! 打包段 */
};

/*!
 * \enum 枚举操作类型
 */
enum {
    OP_UPGRADE_APP = 0, /*! 升级软件 */
    OP_UPGRADE_MODEL,   /*! 升级模型-U盘读取升级文件 */
    OP_EXPORT_IMG,      /*! 导出图片 */
    OP_EXPORT_LOG,      /*! 导出日志 */
    OP_LOOKUP_FILE,     /*! 检索文件*/
    OP_UPGRADE_MODEL_LOCAL, /*! 升级模型-本地读取升级文件 */
    OP_EXPORT_IMG_REMOTE,   /*! 升级模型-远程导出 */
    OP_COPY_FILE,
    OP_TYPE
};

/*!
 * \enum 枚举升级文件位置
 */
enum {
    FILE_UDISK = 1, /*! U盘获取升级文件 */
    FILE_LOCAL      /*! 本地获取升级文件 */
};

/*!
 * \brief 相机参数
 */
struct struCamera
{
    int nPxBegin;   /*! 起始像元 */
    int nPxEnd;     /*! 终止像元 */
    int nEjBegin;   /*! 起始喷嘴 */
    int nEjEnd;     /*! 终止喷嘴 */
};

/*!
 * \brief 像素点坐标参数
 */
struct strPixel
{
    int nX;     /*! 横坐标 */
    int nY;     /*! 纵坐标 */
};

enum {
    MODEL_OUT_Empty = 0,  /*! AIBASE用，无输出 */
    MODEL_OUT_BOX,        /*! 输出kuang*/
    MODEL_OUT_MAT,        /*! 输出识别结果  */
    MODEL_OUT_VECBOXMAT,  /*! 输出vector<Box>, vector<Mat> */
};

/*!
 * \brief 算法参数
 */
struct struArith
{
    bool bEn;
    float fCons;
    float fResizeRatioW;    //! 宽度缩放比例
    float fResizeRatioH;    //! 高度缩放比例
    int nFpgaDataBit;
};

enum {
    SHAP = 0,         /*! Area  */
    SHAP_LENGTH,      /*! Length*/
    SHAP_WIDTH,       /*! Width */
};

struct struShapeArith
{
    bool bEn;
    int nMin;
    int nMax;
};

struct strPaddyArith
{
    bool    DeepGreen; /*! 深绿稻谷 */
    bool    LightGreen;/*! 浅绿稻谷 */
    bool    Mutant;    /*! 突变、圆粒稻谷 */
    std::vector<int> vPaddyEn;  /*! 稻谷品种识别使能 */
};

/*!
* \brief 糙米碾米算法仿真结果
*/
struct structAlgRet {
    structAlgRet(){
        fLength = 0.0;
        fWidth = 0.0;
        fHight = 0.0;
        line_label = false;
        embroy_label = false;
        line_area = 0;
        embroy_area = 0;

        lesion_label = false;
        white_label = false;
        bPstWhit = false;
        bYellowRice = false;
        bLightYellowRice = false;

        lesion_gray = 0;
        lesion_area = 0;
        white_gray = 0;
        white_area = 0;
        fWhiteRate = 0.0;
        fGreenNess = 0.0;
    }

    int     nLabel;         /*! 标签 */
    bool    bErroImg;       /*! 异常标志 */
    bool    tmh;            /*! 透明红米标签 */
    bool    cmbws;          /*! 糙米不完善米标签 */
    bool    hmbws;          /*! 红米不完善米标签 */
    bool    bws;            /*! 不完善米标签 */
    bool    line_label;     /*! 背线标签 */
    bool    embroy_label;   /*! 留胚标签 */
    bool    lesion_label;   /*! 病斑标签 */
    bool    white_label;    /*! 白米标签 */
    bool    bYellowRice;    /*! 黄米标签 */
    bool    Black_Kernel;   /*! 黑稻谷 */
    bool    BlackSpot;      /*! 黑斑稻谷 */
    bool    Contaminant;    /*! 杂质 */
    bool    DeepGreenPaddy; /*! 深绿稻谷 */
    bool    LightGreenPaddy;/*! 浅绿稻谷 */
    bool    FailedKernel;   /*! 变异稻谷 */
    bool    Immature;       /*! 瘪壳 */
    bool    Spiral;         /*! 扭曲稻谷 */
    bool    PureVarity;     /*! 纯种稻谷 */
    bool    MutantContant;  /*! 突变、圆粒稻谷 */
    bool    cm_label;       /*! 糙米标签 */
    bool    redcm_label;    /*! 红糙米标签 */
    bool    brokencm_label; /*! 碎糙米标签 */
    bool    brokenredcm_label; /*! 碎红糙标签 */

    bool    bLightYellowRice;/*! 浅黄粒米标志 */
    bool    bPstWhit;        /*! 姿态异常被抛掉的白米 */
    bool    bBrokenRice;     /*! 碎米标志 */

    bool    Moldy_Paddy;     /*! 霉变稻谷 */
    bool    ChangYa;         /*! 长芽稻谷 */
    bool    ZhongYa;         /*! 中芽稻谷 */
    bool    BaoYa;           /*! 爆芽稻谷 */


    int     line_area;      /*! 背线面积 */
    int     embroy_area;    /*! 留胚面积 */
    int     lesion_area;    /*! 病斑面积 */
    int     white_area;     /*! 白米面积 */
    int     line_gray;      /*! 背线颜色深浅 */
    int     embroy_gray;    /*! 留胚颜色深浅 */
    int     lesion_gray;    /*! 病斑颜色深浅 */
    int     white_gray;     /*! 白米颜色深浅 */
    double  fline_length;   /*! 当前背线米的长度 */
    int     nembroy_num;    /*! 当前米粒留胚识别的角度个数 */
    double  fwhite_rate;    /*! 当前白区域占比 */
    int     nPaddy_Label;   /*! 稻谷品种 */
    double  fLength;        /*! 长度 */
    double  fWidth;         /*! 宽度 */
    double  fHight;         /*! 高度 */
    int     nArea;          /*! 面积 */
    double  fColorRate;     /*! 色差 */
    int     nHDArea;        /*! 黄度面积 */
    int     nLPDRegArea;    /*! 留皮度分子 */
    int     nLPDArea;       /*! 留皮度分母 */
    double  fWhiteRate;     /*! 当前米粒白区域面积占比 */
    double  fBrownYellowAreaRate; /*! 当前米粒黄区域面积占比 */
    double  fRedNess;       /*! 当前红米的红色度 */
    double  fGreenNess;     /*! 当前稻谷的绿色度 */

    int best_angle;         /*! 最佳角度 */
    int best_area;          /*! 最佳角度面积 */
    int best_length;        /*! 最佳角度长度 */

    int nBwsArea;           /*! 不完善面积 */

    Mat bwMat;              /*! 物料二值图（128*384） */
    Mat singleMat;          /*! 分类推理RGB图（128*128） */

    /*! 输出二值结果图像 */
    Mat mat_embroy_dst_img;     /*! 留胚米结果二值图 */
    Mat mat_lesion_dst_img;     /*! 病斑米结果二值图 */
    Mat mat_line_dst_img;       /*! 背线米结果二值图 */
    Mat mat_white_dst_img;      /*! 白米结果二值图 */
    Mat mat_yellow_dst_img;     /*! 深黄米结果二值图 */
    Mat mat_ligthyellow_dst_img;/*! 浅黄米结果二值图 */
    Mat mat_lpd_dst_img;        /*! 留皮度结果二值图 */

    /*! 分级信息（识别区域面积、识别区域长度、深浅划分、颜色划分） */
    double  fYellowDegree;      /*! 当前黄粒米的黄度值 */
};


/*!
 * \enum 纯杂质类型
 */
enum{
    OUTPUT = 0,           /*! 产量 */
    SICKNESS,             /*! 病斑 */
    BELLY_WHITE,          /*! 腹白 */
    CORE_WHITE,           /*! 芯白 */
    DARK_YELLOW,          /*! 深黄 */
    LIGHT_YELLOW,         /*! 浅黄 */
    BROKEN,               /*! 碎米 */
    SMALL_BROKEN,         /*! 小碎米 */
    OTHER_KIND,           /*! 互混 */
    BACKLINE,             /*! 背线 */
    EMBRYO,               /*! 留胚 */
    SKIN_AREA,            /*! 留皮总面积 */
    UNHUSKED,             /*! 稻谷 */
    STONEOTHERKIND,       /*! 石头草籽杂质 */
    IMPURITY_TYPE         /*! 14 */
};

#define IMPURITY_NUM            IMPURITY_TYPE-1  //! 杂质种类

/*!
* \brief 大米化验室算法参数
*/
struct struArithRice
{
    double  nSen[IMPURITY_NUM];      /*! 阈值 */
    double  fOtherKindSen[2];        /*! 互混米阈值 */
    double  nBrokenSen;              /*! 碎米长度阈值 */
    float   fDarkSen[3];             /*! 暗米阈值 */
    bool    isBoolQYS;               /*! 扦样室标志 */
    bool    isLesion;                /*! 病斑分类(调用病斑模型) */
    bool    bErrorNotWhite;          /*! 姿态异常不当做白米 */
    double  holeWhiteGrade;          /*! 整白分级 */
    bool    bEdgeWhiteRice;          /*! 边白计算白标志 */
    int     nEdgeWhiteThr;           /*! 边白米阈值 */

    bool    isBoolZGM;               /*! 蒸谷米标志 */
    int     nHeiBanSen;              /*! 黑斑米阈值 */
    float   nHeiBanRateSen;          /*! 黑斑米面积占比阈值 */
    int     nHeiDianSen;             /*! 黑点米面积阈值 */
    double  fDamageSen;              /*! 损伤米阈值 */
    double  fZGMDarkYellowSen;       /*! 蒸谷米黄米粒阈值 */
    int     nZGMWhiteThr;            /*! 蒸谷米白米阈值 */
    double  fZGMYellowThr;           /*! 黄阈值 */
    float   fZGMLineThr;             /*! 蒸谷米其他背线阈值 */
    float   fZGMRedLineThr;          /*! 蒸谷米红线米阈值 */
//    double  fZGMHoneyRiceThr;        /*! 蒸谷米蜜蜡米阈值 */
//    int     fZGMHoneyRiceGrayThr;    /*! 蒸谷米浅蜜蜡米分级 */
    double   fHoneyRiceGrayThr1;     /*! 蒸谷米蜜蜡米阈值 */
    double   fHoneyRiceGrayThr2;     /*! 蒸谷米浅蜜蜡米阈值 */
    double   fRedLineSen;            /*! 红线米阈值 */
    double   fBranDegreeThr;         /*! 留皮度阈值 */
};

/*!
* \brief 糙米、稻谷、红米化验室算法参数
*/
struct struArithBrown
{
    double  fWhiteThr;               /*! 糯米阈值 */
    int     nBwsThr;                 /*! 不完善阈值 */
    double  fYellowThr;              /*! 黄米阈值 */
    double  fYellowRate;             /*! 黄米分级 */
    double  fWhiteRate;              /*! 糯米分级 */
    double  fBlackPaddyThr;          /*! 黑稻谷阈值 */
    double  fBlackSpotPaddy;         /*! 黑斑稻谷阈值 */
    double  fMutantContant;          /*! 突变稻谷阈值 */
    double  fImmature;               /*! 瘪壳阈值 */
    double  fSpiralThr;              /*! 扭曲阈值 */
    double  fGreenPaddy;             /*! 浅绿稻谷阈值 */
    double  fDeepGreenPaddy;         /*! 深绿稻谷阈值 */
    double  fBrownThr;               /*! 糙米阈值 */
    double  fBaoYaThr;               /*! 爆芽阈值 */
    double  fZhongYaThr;             /*! 中芽阈值 */
    double  fChangYaThr;             /*! 长芽阈值 */
    double  fMoldyPaddytThr;         /*! 发霉阈值 */
    double  fContaminantThr;         /*! 杂质阈值 */
    double  fErroImgThr;             /*! 异常阈值 */
//    vector <strPaddyInfo> vec_paddy_data;    /*! 稻谷品种特征 */
};

extern QMap<int, QByteArray> gSimRetMap;

/*!
* \brief 大米化验室算法仿真结果
*/
class structAlgRetRice {
public:
    structAlgRetRice(){
        //! 输出标签初始化
        bPaddyRice = false;                      // 稻谷标志
        bTransparnet = false;                    // 透明米标志
        bLineRice = false;                       // 背线米标志
        bRedLineRice = false;                    // 红线米标志
        bOtherLineRice = false;                  // 其他背线米标志
        bLesionRice = false;                     // 病斑米标志
        bEmbroyRice = false;                     // 留胚米标志
        bYellowRice = false;                     // 深黄粒米标志
        bLightYellowRice = false;                // 浅黄粒米标志
        bWhiteRice = false;                      // 白米标志
        bEdgeWhiteRice = false;                  // 边白米标志
        bHoleWhiteRice = false;                  // 整白米标志
        bCoreWhiteRice = false;                  // 芯白米标志
        bBrokenRice = false;                     // 碎米标志
        bSBrokenRice = false;                    // 小碎米标志
        bMixedUpRice = false;                    // 互混米标志
        bStoneOtherKind = false;                 // 其它垩杂标志
        bErroImg = false;                        // 异常米标志
        bPosture = false;                        // 姿态异常
        bHoleRice = false;                       // 整米标志
        bImcompleteRice = false;                 // 米尖破碎标志
        bBrannyRice = false;                     // 糠米标志
        bDarkRice = false;                       // 暗米标志
//        bBlackHeadRice = false;                  // 黑头米标志
        bDeepDarkRice = false;                   // 重度暗米标志
        bMildDarkRice = false;                   // 轻度暗米标志
        bPstWhit = false;                        // 姿态异常被抛掉的白米
        bCalWhiteDegree = false;                 // 是否计算白度
        bCalRiceWhiteDegree = false;             // 碎米计算白度
        bPaddyError = false;                     // 稻谷黏连异常
        bImpurityError = false;                  // 杂质黏连异常
        bRedRice = false;                        // 红米标志
        bBroRedRice = false;                     // 碎红米标志
        bDeformedRice = false;                   // 畸形米标志
        bBrokenBrownRice = false;                // 碎糙米
        bWholeBrownRice = false;                 // 整糙米
        bWhitePlastic = false;                   // 白塑料
        bTransPlastic = false;                   // 透明塑

        bKaoHuRice = false;                      // 烤糊米标志
        bHeiBanRice = false;                     // 黑斑米标志
        bHeiDianRice = false;                    // 黑点米标志
        bZongRice = false;                       // 棕米标志
        bHoneyRice = false;                      // 蜜蜡米标志
        bLightHoneyRice = false;                 // 浅蜜蜡米标志
        bHongXianRice = false;                   // 红线米标志
        bHeiXianRice = false;                    // 黑线米标志
        bDamagedRice = false;                    // 损伤米标志
        bDarkYellowRice = false;                 // 深黄米标志
        bTouSeRice = false;                      // 透色米标志
        bZGMWhiteRice = false;                   // 蒸谷米白米标志

        //! 输出变量初始化
        nEveryRiceMaxArea = 0;                   // 当前米粒最大面积
        nEveryRiceAveArea = 0;                   // 当前米粒平均面积
        nEveryRiceBestArea = 0;                  // 当前米粒最佳角度面积
        fEveryRiceVolume = 0.0;                  // 当前米粒的体积
        fEveryRiceLength = 0.0;                  // 当前米粒的长度
        fEveryRiceWidth = 0.0;                   // 当前米粒的宽度
        fEveryRiceWHRate = 0.0;                  // 当前米粒的长宽比
        fEveryRiceThickness = 0.0;               // 当前米粒的厚度

        //! 输出分级信息初始化
        nLesionArea = 0;                         // 病斑米的识别区域面积
        nLesionGray = 0;                         // 病斑米颜色的深浅

        nLineArea = 0;                           // 当前米粒背线识别区域面积
        fLineLength = 0.0;                       // 当前背线米的长度
        nLineGray = 0;                           // 当前背线米颜色的分级
        fLineRBGray = 0.0;
        nWhiteArea = 0;                          // 当前白米的识别区域面积
        nWhiteGray = 0;                          // 当前米粒白识别区域深浅
        fWhiteRate = 0;                          // 当前米粒白区域面积占比
        nEmbroyArea = 0;                         // 当前米粒留胚识别区域面积
        nEmbroyGray = 0.0;                       // 当前米粒留胚识别区域深浅
        nEmbroyNum = 0;                          // 当前米粒留胚识别的角度个数
        fYellowDegree = 0;                       // 当前米粒背线识别区域面积
        nEveryRiceDegreeArea = 0;                //
        fTransparnetGray = 0.0;                  // 当前米白度（不含碎米）
        fNGray = 0.0;                            // 当前米N值均值
        fRiceGray = 0.0;                         // 当前米（含碎米）白度
//        fDarkImgRate = 0.0;                      // 暗米面积占比
        fBlackHeadRiceAreaRate = 0.0;            // 黑头米面积占比
        fDarkImgHT = 0.0;                        // 暗米白度值
        fLRDarkRate = 0.0;                       // LR计算暗米面积比例
        fLRTransRate = 0.0;                      // LR计算透明米面积比例
        fLRYellowRate = 0.0;                     // LR计算黄米面积比例

        fHeiBanAreaRate = 0.0;                   // 黑斑面积比例
        nHeiBanArea = 0;                         // 黑斑面积
        fZGMYellowAreaRate = 0.0;                // 黄面积区域占比
        fZGMWhiteAreaRate = 0.0;                 // 白面积区域占比
        fHongXianLength = 0.0;                   // 红线长度
        nZGMLineArea = 0.0;                      // 蒸谷米背线面积
        fHoneyRiceProb = 0.0;                    // 蜜蜡米得分
        fDamageRiceProb = 0.0;                   // 损伤米得分
        fHoneyRiceGray = 0;
        fl = 0.0;
        fb = 0.0;
    }

    /*! 输出米样类别标签 */
    bool    bPaddyRice;                   /*! 稻谷标志 */
    bool    bTransparnet;                 /*! 透明米标志 */
    bool    bLineRice;                    /*! 背线米标志 */
    bool    bRedLineRice;                 /*! 红线米标志 */
    bool    bOtherLineRice;               /*! 其他背线标志 */
    bool    bLesionRice;                  /*! 病斑米标志 */
    bool    bEmbroyRice;                  /*! 留胚米标志 */
    bool    bYellowRice;                  /*! 深黄粒米标志 */
    bool    bLightYellowRice;             /*! 浅黄粒米标志 */
    bool    bWhiteRice;                   /*! 白米标志 */
    bool    bEdgeWhiteRice;               /*! 边白米标志 */
    bool    bHoleWhiteRice;               /*! 整白米标志 */
    bool    bCoreWhiteRice;               /*! 芯白米标志 */
    bool    bBrokenRice;                  /*! 碎米标志 */
    bool    bSBrokenRice;                 /*! 小碎米标志 */
    bool    bMixedUpRice;                 /*! 互混米标志 */
    bool    bStoneOtherKind;              /*! 其它垩杂标志 */
    bool    bErroImg;                     /*! 异常标志 */
    bool    bPosture;                     /*! 姿态异常 */
    bool    bHoleRice;                    /*! 整米标志 */
    bool    bImcompleteRice;              /*! 米尖破损标志 */
    bool    bBrannyRice;                  /*! 带糠米标志 */
    bool    bDarkRice;                    /*! 暗米标志 */
//    bool    bBlackHeadRice;               /*! 黑头米标志 */
    bool    bDeepDarkRice;                /*! 重度暗米标志 */
    bool    bMildDarkRice;                /*! 轻度暗米标志 */
    bool    bPstWhit;                     /*! 姿态异常被抛掉的白米 */
    bool    bCalWhiteDegree;              /*! 是否计算白度 */
    bool    bCalRiceWhiteDegree;          /*! 碎米是否计算白度 */
    bool    bPaddyError;                  /*! 稻谷黏连异常 */
    bool    bImpurityError;               /*! 杂质黏连异常 */
    bool    bRedRice;                     /*! 红米标志 */
    bool    bBroRedRice;                  /*! 碎红米标志 */
    bool    bDeformedRice;                /*! 畸形米标志 */
    bool    bBrokenBrownRice;             /*! 碎糙米 */
    bool    bWholeBrownRice;              /*! 整糙米 */
    bool    bWhitePlastic;                /*! 白塑料 */
    bool    bTransPlastic;                /*! 透明塑 */

    /*! 蒸谷米输出米样类别标签 */
    bool    bKaoHuRice;                   /*! 烤糊米标志 */
    bool    bHeiBanRice;                  /*! 黑斑米标志 */
    bool    bHeiDianRice;                 /*! 黑点米标志 */
    bool    bZongRice;                    /*! 棕米标志 */
    bool    bHoneyRice;                   /*! 蜜蜡米标志 */
    bool    bLightHoneyRice;              /*! 浅蜜蜡米标志 */
    bool    bHongXianRice;                /*! 红线米标志 */
    bool    bHeiXianRice;                 /*! 黑线米标志 */
    bool    bDamagedRice;                 /*! 损伤米标志 */
    bool    bDarkYellowRice;              /*! 深黄米标志 */
    bool    bTouSeRice;                   /*! 透色米标志 */
    bool    bZGMWhiteRice;                /*! 蒸谷米白米标志 */
//#ifdef Q_OS_UNIX
    Mat RGBMat;                           /*! RGB结果图(128*384) */
    Mat RGBPaddyMat;                      /*! 稻谷RGB结果图(128*384) */
    Mat InfraMat;                         /*! 红外数据复原结果图 */
    Mat RGNMat;                           /*! 红外数据复原rgn结果图 */
    Mat soloRGNMat;                       /*! 红外数据复原单角度rgn结果图 */
    Mat bwMat;                            /*! 物料二值图（128*384） */
    Mat bImg1, bImg2, bImg3;              /*! 角度二值图 */
    Mat singleMat;                        /*! 分类推理RGB图（128*128） */
    Mat segInputMat;                      /*! 分割推理原图（128*512） */
    RotatedRect box1, box2, box3;

    /*! 输出二值结果图像 */
    Mat mat_embroy_dst_img;               /*! 留胚米结果二值图 */
    Mat mat_lesion_dst_img;               /*! 病斑米结果二值图 */
    Mat mat_line_dst_img;                 /*! 背线米结果二值图 */
    Mat mat_white_dst_img;                /*! 白米结果二值图 */
    Mat mat_yellow_dst_img;               /*! 深黄米结果二值图 */
    Mat mat_ligthyellow_dst_img;          /*! 浅黄米结果二值图 */
    Mat mat_dark_img;                     /*! 暗米结果二值图 */
    
//#endif

    /*! 输出每一粒米的面积、体积相关信息 */
    int     best_angle;                    /*! 最佳角度 */
    int     nEveryRiceMaxArea;             /*! 当前米粒最大面积 */
    int     nEveryRiceAveArea;             /*! 当前米粒平均面积 */
    int     nEveryRiceBestArea;            /*! 当前米粒最佳角度面积 */
    double  fEveryRiceVolume;              /*! 当前米粒的体积 */
    double  fEveryRiceLength;              /*! 当前米粒的长度 */
    double  fEveryRiceWidth;               /*! 当前米粒的宽度 */
    double  fEveryRiceWHRate;              /*! 当前米粒的长宽比 */
    double  fEveryRiceThickness;           /*! 当前米粒的厚度 */

    /*! 分级信息（识别区域面积、识别区域长度、深浅划分、颜色划分） */
    int     nLesionArea;                   /*! 当前病斑米的识别区域面积 */
    int     nLesionGray;                   /*! 当前病斑米颜色的深浅 */
    int     nLineArea;                     /*! 当前米粒背线识别区域面积 */
    double  fLineLength;                   /*! 当前背线米的长度 */
    int     nLineGray;                     /*! 当前背线米颜色的分级 */
    double  fLineRBGray;                   /*! 当前背线米颜色红蓝色差 */
    //int     nWhiteDegreeArea;              /*! 当前白米计算垩白度的面积 */
    int     nWhiteArea;                    /*! 当前白米的识别区域面积 */
    int     nWhiteGray;                    /*! 当前米粒白的颜色深浅 */
    double  fWhiteRate;                    /*! 当前米粒白区域面积占比 */
    int     nEmbroyArea;                   /*! 当前米粒留胚识别区域面积 */
    double  nEmbroyGray;                   /*! 当前米粒留胚的颜色深浅 */
    int     nEmbroyNum;                    /*! 当前米粒留胚识别的角度个数 */
    double  fYellowDegree;                 /*! 当前黄粒米的黄度值 */
    //int     bHuHun;                        /*! 品种互混,0:丰两优；1:黄花粘 */
    int     nEveryRiceDegreeArea;          /*! 当前白米计算垩白度的面积 */
    double  fTransparnetGray;              /*! 当前米(不含碎米)白度 */
    double  fNGray;                        /*! 当前米N均值 */
    double  fRiceGray;                     /*! 当前米(含碎米)白度 */
//    double  fDarkImgRate;                  /*! 暗米面积占比 */
    double  fBlackHeadRiceAreaRate;        /*! 黑头米面积占比 */
    double  fDarkImgHT;                    /*! 暗米面积白度值 */
    double  fLRDarkRate;                   /*! LR计算暗米面积比例 */
    double  fLRTransRate;                  /*! LR计算透明米面积比例 */
    double  fLRYellowRate;                 /*! LR计算黄米面积比例 */

    /*! 蒸谷米分级信息 */
    double   fHeiBanAreaRate;              /*! 黑斑面积比例 */
    int      nHeiBanArea;                  /*! 黑斑面积 */
    double   fZGMYellowAreaRate;           /*! 黄面积区域占比 */
    double   fZGMWhiteAreaRate;            /*! 黄面积区域占比 */
    double   fHongXianLength;              /*! 红线长度 */
    int      nZGMLineArea;                  /*! 蒸谷米背线面积 */
    double   fHoneyRiceProb;               /*! 蜜蜡米得分 */
    double   fDamageRiceProb;              /*! 损伤米得分 */
    double   fHoneyRiceGray;               /*! 蜜蜡米灰度 */
    double   fl;
    double   fb;
};

/*!
 * \brief 物料信息
 */
struct struMaterial
{
public:
    struMaterial(void) {}
    //struMaterial(QRect _rect, int _nLbl, float _fCons) {rect = _rect, nLbl = _nLbl, fCons = _fCons;}

    QRect rect;
    int nLbl;
    float fCons;
};

/*!
 * \brief 模型信息
 */
#pragma pack(push)
#pragma pack(1)
typedef struct _Model {
    char path[MAX_NAME];
    char cfg[MAX_NAME];
    char cnf[MAX_NAME];
} Model;

typedef struct _ModelInfo {
    int id;
    int state;              /*! 模型加载状态 0：正常；-1：失败*/
    Model modes[MAX_MODEL];
} ModelInfo;
#pragma pack(pop)

typedef enum{
    MODEL_FL = 0,     /*! 分类模型 */
    MODEL_FG,         /*! 分割模型 */
    MODEL_ZGM,        /*! 蒸谷米模型 */
    MODEL_BROWN,      /*! 糙米模型 */
    MODEL_DG,         /*! 稻谷分类模型 */
    MODEL_DG_VARIETY, /*! 稻谷品种模型 */
    MODEL_MILL,       /*! 碾米模型 */
    MODEL_MILL_FG,    /*! 碾米模型 */
    MODEL_DARK,       /*! 暗米模型 */
    MODEL_EDGEWHITE,  /*! 边白模型 */
    MODEL_LESION,     /*! 病斑模型 */
    MODEL_SUM
}MODEL_TYPE;

typedef struct _Buffer {
    char pDataUsb[MAX_CAM][SINGLE_IMG_SIZE];
    char pDataUpload[MAX_CAM][SINGLE_IMG_SIZE*BUFFER_SIZE];
    char pData[IMG_ROW_256*IMG_PIXEL_256*MAX_CAM*MAX_CAM*BUFFER_SIZE];
    char pInfraData[IMG_ROW_256*IMG_PIXEL_256*MAX_CAM*MAX_CAM*BUFFER_SIZE];

//    char *pDataUpload_Quectel[MAX_CAM];
//    char *pDataUpload_bad[MAX_CAM];

} Buffer;

extern Buffer gBuffer;

/*!
 * \brief 全局参数类
 */
class MyParams
{
public:
    MyParams();
    void init(void);                       /*! 初始化 */
    void save(void);                       /*! 保存 */
    void resetShare(void);                 /*! 重置共享参数 */
    void lookupModels(int modelIndex = 0); /*! 遍历模型 */
    int getAddr(void);                     /*! 获取RK板地址 */
    void saveAddr(int nAddr);              /*! 保存RK板地址 */
    void clearModels();                    /*! 清空模型 */

public:
    /** 全局参数 - 保存 */
    int nCamNum;
    struCamera sCam[MAX_CAM];
    struArith sArith[MAX_CAM][ARITH_MAX];
    struShapeArith sShapeArith[MAX_CAM][3];
    int nRowCap;
    int nRowRsv;
    int nBorderVal; //! 边界阈值
    int nSizeVal;   //! 尺寸阈值
    int nResizeLimit;    //! 压缩阈值
    float fRatioVal;        //! 压缩比例
    int nEdageCutVal;       //! 分割切边缘圈数
    bool bArithAnd[ARITH_MAX];  //! 上下视或前后视相与
    float fAndCons; //! 相与阈值
    bool bRectMirror;       //! 物料框镜像
    int nBoardAddr; //! 记录RK板地址
    int nModelType;

    int nGoodLabelId;
    int nBdThreshold;
    float fSeparateCoeff;

    bool bDilateEn[ARITH_MAX];
    int nDilateVal;
    int nShapeUsePre;
    int nShapeCutRow;

    bool bSaveEn[ARITH_MAX];

    /** 共享参数 - 不保存 */
    int nImgWid;
    int nImgHei;
    int nImgSize;
    int nImgBadDataSize;
    int nRowSize;       //! 单幅图像一行数据量
    int nRowSizeTotal;  //! 合并图像一行数据量
    int nPktRow;        //! 单个UDP包对应的图像行数
    bool bGpuFree;      //! GPU空闲标志
    bool bOpeFree;      //! GPU空闲标志
    bool bSimulate;     //! 仿真标志位
    QList<int> simList; //! 仿真索引列表

    int nSaveType;      //! 图像保存类型
    int nOpType;        //! 执行操作类型
    int nOpStat;        //! 执行操作状态
    bool bDiskIsFull;   //! 磁盘满标志
    int nExportStat;    //! 图片导出状态
    int nConvertPercent;//! 图片转换百分比
    QString strDirLabelImg; //! 标签图保存目录

    uchar nBGType;
    int nBGColorThreshold;
    int nBGColorRatio;
    int nEffectMaterialPoint;
    int nSaveBGCount;
    int nEffectImageCount;        //! 有效图片数量
    int nModelHeight;             //! 模型对应的高度
    int nModelWidth;
    int nModelOutputType[MODEL_SUM]; //! 模型输出类型（0:cv_Mat, 1:Bbox）
    QString sModelType;
    bool bFPGAEn;                 //! need FPGA arith result
    uint nBdCurRowId;
    bool bBdDataReady;

    /** save statistic data*/
    bool bStatisticEnable;
    uint pLblNum[MAX_CAM][ARITH_MAX];

    /** 计时 */
    steady_clock::time_point tRcv;
    steady_clock::time_point tPre;
    steady_clock::time_point tInfer;
    steady_clock::time_point tEject;

    /** 图像分辨率*/
    int resolution;
    int rowsPerUdpPkt;

    /** 像素维度 */
    int pixelDepth;

    /** 模型信息*/
    ModelInfo struModeInfos;

    /** 升级文件名*/
    int upgradeModelId;
    QString upgradeFile;

    /** 查找文件类型*/
    QString lookupType;

    /** 机型信息*/
    int machine;

    /** 超时阈值*/
    float timeThreshold;

    int nImgNum;        //! 米粒总数
    int nImgRcv[MAX_CAM];//! 图像接收的次数
    long    nDisplayNum[MAX_CAM];          /*! 界面显示图片刷新速率 */
    int nImgInter;       //! 图像推理的次数
    bool bBigPic;       //! 是否是大图256*256

    bool sorterOn;
    uint nErrorPktCount;
    uint nTotalCout;

    int nMatType;       //! 物料类型
    int nSceneType;     //! 场景类型
    int nScene;         //! 扦样室、品控室、产线

    int nFPGABadDataR;

    struArithRice strAlgRice;   //! 大米算法参数

    struArithBrown strAlgBrown; //! 糙米算法参数

    strPaddyArith sPaddyArith;  //! 稻谷算法参数
};

extern MyParams gParams;

#endif // MYPARAMS_H
