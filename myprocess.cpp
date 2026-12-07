#include "myprocess.h"

#include "3rdparty/qjson/qjson.h"
#include "sched.h"
#include <QProcess>
#include <pthread.h>
#include <sys/syscall.h>
#include <unistd.h>

using namespace QJson;

/*!
 * \brief 数据处理类
 * \param parent
 */
MyProcess::MyProcess(QObject *parent) : QObject(parent)
{
  //_init();    //! 深度算法初始化

  //! 数据缓存
  m_pData = new char[SINGLE_IMG_SIZE];

  sltResetPxOfEj();
  m_bIsFirstImg = true;
  m_nVarietyModel = VARIETY_MODEL_NNN;
}

/*!
 * \brief MyProcess::~MyProcess
 */
MyProcess::~MyProcess() { delete (m_pData); }

#ifdef Q_OS_UNIX
/*!
 * \brief char*转Mat
 * \param pImg
 * \param nImgRow
 * \param nImgCol
 * \param nChannels
 * \param outImg
 */
void MyProcess::arrayToMat(const char *pImg, int nImgRow, int nImgCol,
                           int nChannels, cv::Mat &outImg)
{
  if (nChannels == 3) {
    outImg = cv::Mat::zeros(nImgRow, nImgCol, CV_8UC3);
    if (outImg.isContinuous()) {
      memcpy(outImg.data, pImg, nImgRow * nImgCol * 3);
    } else {
      int offset = 0;
      int stepSize = nImgCol * 3;
      for (int i = 0; i < nImgRow; i++) {
        uchar *pPtr = outImg.ptr<uchar>(i);
        memcpy(outImg.data, pImg + offset, stepSize);
        offset += stepSize;
      }
    }
  } else {
    outImg = cv::Mat::zeros(nImgRow, nImgCol, CV_8U);
    memcpy(outImg.data, pImg, nImgRow * nImgCol);
  }
}
#endif

/*!
 * \brief 槽：数据处理
 * \param pData：图像数据
 * \param nRow：起始行
 */
void MyProcess::sltStartProcess(int nRow)
{
  //! 行号为1时清空耗时统计信息
  m_nRow = nRow;
  // if (nRow == 1) {
  //     _clearStatisticTime();
  // }
  gParams.bGpuFree = false;

#if 1
  //! 处理数据
  auto tPre = high_resolution_clock::now();

  int nPixel = IMG_PIXEL, nImgRow = IMG_ROW;
  if (gParams.bBigPic) {
    nPixel = IMG_PIXEL_256;
    nImgRow = IMG_ROW_256;
  }
  int picSize = nImgRow * nPixel * MAX_CAM * MAX_CAM;

  QByteArray data, infra_data;
  data.append(gBuffer.pData + m_nRow * picSize, picSize);
  infra_data.append(gBuffer.pInfraData + m_nRow * picSize, picSize);

  int index = ++gParams.nImgInter;
  gParams.nSaveType = SAVE_RAW;
  //! 若保存原始图像则不再进行算法推理
  if (false /*gParams.nSaveType == SAVE_RAW*/) {
    QString name = QString("%1png/%2.png").arg(HOME).arg(index);
    QString infra_name = QString("%1png/infra_%2.png").arg(HOME).arg(index);
    QImage img((uchar *)data.data(), IMG_PIXEL * MAX_CAM, IMG_ROW,
               QImage::Format_RGB888);
    img.save(name);
    QImage infra_img((uchar *)infra_data.data(), IMG_PIXEL * MAX_CAM, IMG_ROW,
                     QImage::Format_RGB888);
    infra_img.save(infra_name);
  }
#endif

  Mat img = Mat::zeros(nImgRow, nPixel * MAX_CAM, CV_8UC3);
  Mat infra_img = Mat::zeros(nImgRow, nPixel * MAX_CAM, CV_8UC3);
  memcpy(img.data, data.data(), picSize);
  memcpy(infra_img.data, infra_data.data(), picSize);

  //! 深度推理
  _inferQuectel(gParams.nImgInter, img, infra_img);

  auto tInfer = high_resolution_clock::now();
  double cost = duration<float, std::milli>(tInfer - tPre).count();
  printf("cost=%f\n", cost);
  fflush(0);

  //_statisticTime();

EXIT:
  gParams.bGpuFree = true;

  //    emit sigProcessFinished(nSaveFlag);
}

void MyProcess::sltInitSocket()
{
  cpu_set_t mask;
  CPU_ZERO(&mask);
  CPU_SET(5, &mask);
  pid_t tid = static_cast<pid_t>(syscall(SYS_gettid));
  int syscallres = sched_setaffinity(tid, sizeof(mask), &mask);
  if (syscallres) {
    printf("Failed to set affinity, cpu=5\n");
  }

  _init(); //! 深度算法初始化
}

/*!
 * \brief 重置喷阀对应像元
 */
void MyProcess::sltResetPxOfEj()
{
  memset(m_pEjBegin, 0, sizeof(m_pEjBegin));
  memset(m_pEjEnd, 0, sizeof(m_pEjEnd));

  for (int i = 0; i < gParams.nCamNum; i++) {
    int nPxTotal = gParams.sCam[i].nPxEnd - gParams.sCam[i].nPxBegin + 1;
    int nEjTotal = gParams.sCam[i].nEjEnd - gParams.sCam[i].nEjBegin + 1;
    float fAvr = (float)nPxTotal / nEjTotal;

    m_pEjBegin[i][gParams.sCam[i].nEjBegin] = gParams.sCam[i].nPxBegin;
    m_pEjEnd[i][gParams.sCam[i].nEjBegin] =
        gParams.sCam[i].nPxBegin + fAvr - 0.5;
    for (int j = 1; j < nEjTotal; j++) {
      int index = j + gParams.sCam[i].nEjBegin;
      m_pEjBegin[i][index] = m_pEjEnd[i][index - 1] + 1;
      m_pEjEnd[i][index] = gParams.sCam[i].nPxBegin + (j + 1) * fAvr - 0.5;
    }
    m_pEjEnd[i][gParams.sCam[i].nEjEnd] = gParams.sCam[i].nPxEnd;
  }
}

/*!
 * \brief 槽：重置模型
 * \param index：模型索引
 */
void MyProcess::sltResetModel(short index)
{
#ifdef QUECTEL
  QString strPath = QString("%1Model%2").arg(CNF_DIR).arg(index);
  QDir dir;
  if (!QDir(strPath).exists()) {
    qDebug("path:%s not exist", strPath.toStdString().data());
    return;
  }

#ifndef PRODUCT_CROP
  dir.setPath(strPath);
  QStringList filters;
  filters << "*.dlc" << "*.mydlc";
  QStringList files = dir.entryList(filters);
  if (files.size() > 0) {
    //! 删除同样关键字模型文件
    dir.setPath(CNF_DIR);
    dir.setFilter(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    QFileInfoList fileInfos =
        dir.entryInfoList(QStringList() << "*.dlc" << "*.mydlc");
    QStringList searchList;
    searchList << "Paddy" << "Variety";
    foreach (QFileInfo file, fileInfos) {
      foreach (QString search, searchList) {
        if (file.absoluteFilePath().contains(search)) {
          QString sCmd =
              gFlow.getCmd(QString("rm -f %1").arg(file.absoluteFilePath()));
          SystemCmd(sCmd.toLatin1().data());
        }
      }
    }

    //! 拷贝新模型文件
    QProcess process;
    for (int j = 0; j < files.size(); j++) {
      QString curFile = files.at(j);
      if (curFile.contains("Paddy") || curFile.contains("Variety")) {
        QString sCmd = gFlow.getCmd(QString("cp -f %1Model%2/%3 %4")
                                        .arg(CNF_DIR)
                                        .arg(index)
                                        .arg(curFile)
                                        .arg(CNF_DIR));
        SystemCmd(sCmd.toLatin1().data());
        process.start(gFlow.getCmd(QString("sync")));
        process.waitForFinished();
      }
    }

    QString sCmd = gFlow.getCmd(QString("cp -f %1Model%2/labels %3")
                                    .arg(CNF_DIR)
                                    .arg(index)
                                    .arg(CNF_DIR));
    SystemCmd(sCmd.toLatin1().data());
    process.start(gFlow.getCmd(QString("sync")));
    process.waitForFinished();
  }
#else
  QDir cnfDir(CNF_DIR);
  QFileInfoList oldFiles =
      cnfDir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
  foreach (QFileInfo oldFile, oldFiles) {
    const QString fileName = oldFile.fileName();
    if (fileName == "log.txt" || fileName.startsWith("cnf")) {
      continue;
    }
    if (!QFile::remove(oldFile.absoluteFilePath())) {
      printf("%s %d: Failed to remove file: %s\n", __FUNCTION__, __LINE__,
             oldFile.absoluteFilePath().toStdString().c_str());
      fflush(0);
    }
  }
#endif
  gParams.struModeInfos.id = index;
  gParams.lookupModels(index);
  _init();
#endif
}

/*!
 * \brief 槽：删除模型
 * \param index：模型索引
 */
void MyProcess::sltDelModel(short index)
{
#ifdef QUECTEL
  QString strPath = QString("%1Model%2").arg(CNF_DIR).arg(index);
  QDir dir;
  if (!QDir(strPath).exists()) {
    qDebug("path:%s not exist", strPath.toStdString().data());
    return;
  }

  if (gParams.struModeInfos.id == index) {
    qDebug("Model %d is using, delete not allow", index);
    return;
  }

  dir.setPath(strPath);
  dir.removeRecursively();

  QProcess process;
  for (int i = index + 1; i < 10; i++) {
    QString tmpPath = QString("%1Model%2").arg(CNF_DIR).arg(i);
    if (!QDir(tmpPath).exists())
      continue;

    QString sCmd = gFlow.getCmd(QString("mv %1Model%2/ %3Model%4/")
                                    .arg(CNF_DIR)
                                    .arg(i)
                                    .arg(CNF_DIR)
                                    .arg(i - 1));
    SystemCmd(sCmd.toLatin1().data());
    process.start(gFlow.getCmd(QString("sync")));
    process.waitForFinished();
  }
#endif
}

/*!
 * \brief 槽：重置阈值
 */
void MyProcess::sltResetThreshold()
{
  if (gParams.sModelType.contains("Det")) {
    float fThreshold[ARITH_MAX];

    for (int i = 0; i < ARITH_MAX; i++) {
      float fCons = 1.0;
      for (int j = 0; j < gParams.nCamNum; j++) {
        if (gParams.sArith[j][i].bEn) {
          if (gParams.sArith[j][i].fCons < fCons) {
            fCons = gParams.sArith[j][i].fCons;
          }
        }
      }
      fThreshold[i] = fCons;
    }

    int *pNClass = (int *)m_quectel[MODEL_FL]->getParam(GET_PARAM::DET_NCLASS);
    m_quectel[MODEL_FL]->setParam(SET_PARAM::DET_SCORETHRESH, fThreshold,
                                  ((*pNClass) < ARITH_MAX) ? (*pNClass)
                                                           : ARITH_MAX);
  } else if (gParams.sModelType.contains("Seg_Reg")) {
    float val = gParams.fSeparateCoeff;
    m_quectel[MODEL_FL]->setParam(SET_PARAM::SEGREG_REGTHRESH, &val, 1);
    m_quectel[MODEL_FL]->setFpgaBdPointsThr(gParams.nBdThreshold);
    m_quectel[MODEL_FL]->setFpgaNClasses(gParams.nGoodLabelId);
    qDebug("nGoodLabelId = %d, nBdThreshold = %d", gParams.nGoodLabelId,
           gParams.nBdThreshold);
  }

  if (gParams.bFPGAEn && gParams.sModelType.contains("Det")) {
    std::unordered_map<int, std::vector<int>> map_inDetTradPair;
    for (int nLabelId = 0; nLabelId < ARITH_MAX; nLabelId++) {
      if (gParams.sArith[CAM_1][nLabelId].nFpgaDataBit >= 0) {
        std::vector<int> v_tmpBites = {
            (gParams.sArith[CAM_1][nLabelId]
                 .nFpgaDataBit)}; // FPGA arith results
        std::pair<int, std::vector<int>> tmpPair =
            std::make_pair(nLabelId, v_tmpBites);
        printf("set label = %d, FpgaBit = %d\n", nLabelId,
               gParams.sArith[CAM_1][nLabelId].nFpgaDataBit);
        fflush(0);
        map_inDetTradPair.insert(tmpPair);
      }
    }
    m_quectel[MODEL_FL]->setFpgaMask(
        map_inDetTradPair); // 设置FPGA数值与预测类别的映射关系
    m_quectel[MODEL_FL]->setFpgaNClasses(ARITH_MAX); // 设置FPGA类别数
    m_quectel[MODEL_FL]->setFpgaBdPointsThr(20);     // 设置坏点数
  }
}

/*!
 * \brief 深度算法初始化
 */
void MyProcess::_init()
{
  _initQuectel();

  _initInfra();
}

void MyProcess::_initInfra()
{
#ifdef QUECTEL
  if (m_InfraReg) {
    delete m_InfraReg;
  }
  m_InfraReg = nullptr;

  std::string dlcStr;
  dlcStr = std::string(gParams.struModeInfos.modes[MODEL_DARK].cfg);

  if (dlcStr != "NULL") {
    std::string str1 = QString("%1").arg(CNF_DIR).toLocal8Bit().constData();
    std::string model = str1 + dlcStr;
    std::string str_bk_model = str1 + "lr_bk_model.mzw_lr2";
    std::string str_json = str1 + "config.json";

    if (QFile::exists(QString::fromStdString(str_bk_model))) {
      m_InfraReg = new Infra(model, str_bk_model, str_json.c_str());
    }
  }
#endif
}

/*!
 * \brief 初始化-Quectel
 */
void MyProcess::_initQuectel()
{
  gParams.nModelHeight = 0;
  gParams.nModelWidth = 0;
  for (int i = 0; i < MODEL_SUM; i++)
    gParams.nModelOutputType[i] = MODEL_OUT_BOX;
  gParams.sModelType = "Det";

  //! 加载分类、分隔dlc模型及config.txt文件
  for (int i = 0; i < MODEL_SUM; i++) {
    //! 若已初始化则删除
    if (m_quectel[i]) {
      delete m_quectel[i];
      m_quectel[i] = nullptr;
    }

    if (i == MODEL_DARK)
      continue;

    std::string dlcStr, cfgStr;
    dlcStr = std::string(gParams.struModeInfos.modes[i].cfg);
    cfgStr = std::string(gParams.struModeInfos.modes[i].cnf);

    if (cfgStr == "NULL" || dlcStr == "NULL") {
      gParams.struModeInfos.state = -1;
      printf("end _initQuectel failed (cfg NULL )----\n");
      fflush(0);
    } else {
#ifndef PRODUCT_CROP
      std::string str1 = QString("%1").arg(CNF_DIR).toLocal8Bit().constData();
      printf("%s %d: PRODUCT_CROP=undefined, model_dir=%s\n", __FUNCTION__,
             __LINE__, str1.c_str());
#else
      std::string str1 = QString("%1Model%2/")
                             .arg(CNF_DIR)
                             .arg(gParams.struModeInfos.id)
                             .toLocal8Bit()
                             .constData();
      printf("%s %d: PRODUCT_CROP=defined, model_id=%d, model_dir=%s\n",
             __FUNCTION__, __LINE__, gParams.struModeInfos.id, str1.c_str());
#endif
      fflush(0);
      std::string dlc_file = str1 + dlcStr;
      std::string cfg_file = str1 + cfgStr;

      printf("%s %d: Initializing Quectel model %d\n", __FUNCTION__, __LINE__,
             i);
      fflush(0);
      std::cout << "dlc_file: " << dlc_file << std::endl;
      std::cout << "cfg_file: " << cfg_file << std::endl;

      QFile file(QString::fromStdString(dlc_file));
      if (file.size() <= 0) {
        gParams.struModeInfos.state = -1;
        printf("end _initQuectel failed (file size < 0 )----\n");
        fflush(0);
        return;
      }

      m_quectel[i] = new AI_Agent(dlc_file.c_str(), cfg_file.c_str());

      if (!m_quectel[i]->isAvailable()) {
        printf("SNPE Engine not available\n");
        gParams.struModeInfos.state = -1;
        return;
      } else {
        gParams.struModeInfos.state = 0;
        //                gParams.nModelHeight =
        //                m_quectel[i]->getModelInputHeight();
        //                gParams.nModelWidth =
        //                m_quectel[i]->getModelInputWidth();
        gParams.nModelOutputType[i] = (int)m_quectel[i]->getModelOutputType();
        //                gParams.sModelType =
        //                QString::fromStdString(m_quectel->getModelType());
        //                gBuffer.pDataUpload_Quectel[0] =
        //                (char*)(m_quectel->getInputPointer());
        //                gBuffer.pDataUpload_bad[0] =
        //                (char*)(m_quectel->getFpgaDataPointer());

        float rows[20] = {128};
        m_quectel[i]->setParam(SET_PARAM::CLS_INWIDTH, rows, 128);
        m_quectel[i]->setParam(SET_PARAM::CLS_INHEIGHT, rows, 128);

        if (MODEL_DG_VARIETY == i) {
          QString dlcFile = QString::fromStdString(dlcStr);
          QStringList strLst = dlcFile.split('-');
          QString tmp = strLst.last();
          if (tmp.startsWith("013_")) {
            m_nVarietyModel = VARIETY_MODEL_RGN;
          } else
            m_nVarietyModel = VARIETY_MODEL_NNN;
        }

        //_runTestQuectel();
      }
    }
  }
}

/*!
 * \brief 清空物料框
 */
void MyProcess::_clearRect()
{
  for (int i = 0; i < gParams.nCamNum; i++) {
    m_vRect[i].clear();
    m_vMaterial[i].clear();
    m_vRectSave[i].clear();
    for (int j = 0; j < ARITH_MAX; j++) {
      m_vRectAnd[i][j].clear();
    }

    m_sMat[i].vPre = m_sMat[i].vNext;
    m_sMat[i].vCur.clear();
    m_sMat[i].vNext.clear();
  }

  if (!resultTransfer.isEmpty()) {
    resultTransfer.clear();
  }
}

void MyProcess::_inferQuectel(int nPicId, Mat &img, Mat &infra_img)
{
  if (MATERIAL_RICE == gParams.nMatType ||
      MATERIAL_STICKY == gParams.nMatType ||
      MATERIAL_STEAM_RICE == gParams.nMatType ||
      MATERIAL_THAI_RICE == gParams.nMatType ||
      MATERIAL_HOMMALI_RICE == gParams.nMatType ||
      MATERIAL_THAI_FRAGRANT_RICE == gParams.nMatType ||
      MATERIAL_THAI_PARBOILED_RICE == gParams.nMatType) {
    _inferRice(nPicId, img, infra_img);
  } else if (MATERIAL_BROWN == gParams.nMatType &&
             SCENE_SORT == gParams.nScene &&
             SCENE_SORT_MILL == gParams.nSceneType) {
    _inferMill(nPicId, img, infra_img);
  } else if (MATERIAL_THAI_PADDY == gParams.nMatType) {
    _inferPaddy(nPicId, img, infra_img);
  } else if (MATERIAL_PADDY == gParams.nMatType) {
    _inferDemesticPaddy(nPicId, img, infra_img);
  } else if (MATERIAL_CROP == gParams.nMatType) {
    _inferCrop(nPicId, img, infra_img);
  } else {
    _inferBrown(nPicId, img, infra_img);
  }
}

void MyProcess::_inferRice(int nPicId, Mat &img, Mat &infra_img)
{
  structAlgRet sAlgRet;
  structAlgRetRice sAlgRetRice;

  sAlgRetRice.bImg1 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.bImg2 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.bImg3 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.singleMat = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.segInputMat = cv::Mat::zeros(128, 512, CV_8UC3);

  //! 分类前处理
  m_quectel[MODEL_FL]->preProcessMYFVA2(img, infra_img, sAlgRet,
                                        gParams.strAlgRice, sAlgRetRice);

  //! 分类
  m_quectel[MODEL_FL]->prepareImgData(sAlgRetRice.singleMat);
  m_quectel[MODEL_FL]->doInference();

  std::vector<BBox> vBBox;
  if (gParams.nModelOutputType[MODEL_FL] == MODEL_OUT_BOX)
    m_quectel[MODEL_FL]->requestBoxResults(vBBox);
  else
    m_quectel[MODEL_FL]->requestMatResults();

  //! A2分类后处理
  if (!sAlgRetRice.bErroImg)
    m_quectel[MODEL_FL]->filterForMyfvA2Cls(vBBox, gParams.strAlgRice,
                                            sAlgRetRice);

  //! 稻谷，碎糙，整糙，异常，杂质不作分割处理
  if (!sAlgRetRice.bPaddyRice && !sAlgRetRice.bBrokenBrownRice &&
      !sAlgRetRice.bWholeBrownRice && !sAlgRetRice.bErroImg &&
      !sAlgRetRice.bStoneOtherKind && !sAlgRetRice.bWhitePlastic &&
      !sAlgRetRice.bTransPlastic) {
    //! 分割
    m_quectel[MODEL_FG]->prepareImgData(sAlgRetRice.segInputMat.data);
    m_quectel[MODEL_FG]->doInference();

    std::vector<BBox> vBBox_FG;
    Mat matRst;
    if (gParams.nModelOutputType[MODEL_FG] == MODEL_OUT_BOX)
      m_quectel[MODEL_FG]->requestBoxResults(vBBox_FG);
    else
      matRst = m_quectel[MODEL_FG]->requestMatResults();

    //! 蒸谷米通过检测
    std::vector<BBox> DetBBox;
    if (gParams.strAlgRice.isBoolZGM) {
      m_quectel[MODEL_ZGM]->prepareImgData(img);
      m_quectel[MODEL_ZGM]->doInference();

      if (gParams.nModelOutputType[MODEL_ZGM] == MODEL_OUT_BOX)
        m_quectel[MODEL_ZGM]->requestBoxResults(DetBBox);
      else
        m_quectel[MODEL_ZGM]->requestMatResults();
    }

    //! 暗米LR检测
    Mat ori_img2 = Mat::zeros(img.size(), CV_8UC3);
    Mat mat_element1 = getStructuringElement(MORPH_RECT, Size(3, 3));
    Mat bwimg, outputimg;
    int outputarea[3] = {0};
    morphologyEx(sAlgRetRice.bwMat, bwimg, MORPH_ERODE, mat_element1);
    m_InfraReg->_MyRiceReg(img, ori_img2, 0, img.cols, bwimg, outputimg,
                           outputarea);
    double rate_dark = 0.0, rate_tm = 0.0, rate_yellow = 0.0;
    if (outputarea[0] + outputarea[1] + outputarea[2] > 0) {
      sAlgRetRice.fLRDarkRate = 100.0 * outputarea[0] /
                                (outputarea[0] + outputarea[1] + outputarea[2]);
      sAlgRetRice.fLRTransRate =
          100.0 * outputarea[1] /
          (outputarea[0] + outputarea[1] + outputarea[2]);
      sAlgRetRice.fLRYellowRate =
          100.0 * outputarea[2] /
          (outputarea[0] + outputarea[1] + outputarea[2]);
    }

    //! 边白检测
    m_quectel[MODEL_EDGEWHITE]->prepareImgData(sAlgRetRice.InfraMat.data);
    m_quectel[MODEL_EDGEWHITE]->doInference();

    std::vector<BBox> vecBox;
    std::vector<cv::Mat> vecMat;
    if (gParams.nModelOutputType[MODEL_EDGEWHITE] == MODEL_OUT_VECBOXMAT) {
      m_quectel[MODEL_EDGEWHITE]->requestVecBoxMatResults(vecBox, vecMat);
    }

    //! 分割后处理
    m_quectel[MODEL_FG]->filterForMyfvA2Seg(img, infra_img, matRst, DetBBox,
                                            vecMat, vecBox, gParams.strAlgRice,
                                            sAlgRetRice);

    //! 蒸谷米通过检测
    std::vector<BBox> lesionBBox;
    if (false && gParams.strAlgRice.isLesion && sAlgRetRice.bLesionRice) {
      m_quectel[MODEL_LESION]->prepareImgData(img);
      m_quectel[MODEL_LESION]->doInference();

      if (gParams.nModelOutputType[MODEL_LESION] == MODEL_OUT_BOX)
        m_quectel[MODEL_LESION]->requestBoxResults(lesionBBox);
      else
        m_quectel[MODEL_LESION]->requestMatResults();

      //! 分类结果，根据labels文件读取
      int nLabel = 0;
      float fprob = 0.0;
      for (std::size_t i = 0; i < lesionBBox.size(); ++i) {
        BBox box = lesionBBox[i];
        if (fprob < box.prob) {
          fprob = box.prob;
          nLabel = box.label;
        }
      }
      printf("lesion label: %d\n", nLabel);
      fflush(0);
    }

    //! 保存仿真信息
    Mat white = sAlgRetRice.mat_white_dst_img / 255;
    Mat lesion = sAlgRetRice.mat_lesion_dst_img / 255 * 2;
    Mat embroy = sAlgRetRice.mat_embroy_dst_img / 255 * 4;
    Mat line = sAlgRetRice.mat_line_dst_img / 255 * 8;
    Mat yellow = sAlgRetRice.mat_yellow_dst_img / 255 * 16;
    Mat light_yellow = sAlgRetRice.mat_ligthyellow_dst_img / 255 * 32;
    Mat dark_img = sAlgRetRice.mat_dark_img / 255 * 64;

    Mat tmp = white + lesion + embroy + line + yellow + light_yellow + dark_img;

    std::vector<int> param;
    param.push_back((IMWRITE_PNG_COMPRESSION));
    param.push_back(9);

    steady_clock::time_point b = steady_clock::now();

    std::vector<uchar> encodedData;
    bool bRet = cv::imencode(".png", tmp, encodedData, param);

    // 检查编码是否成功
    if (!bRet) {
      gFlow.saveInfo(QString("Failed to encode image:%1.").arg(nPicId));
    } else {
      QByteArray whiteArray(reinterpret_cast<const char *>(encodedData.data()),
                            static_cast<int>(encodedData.size()));
      QByteArray img64 = whiteArray.toBase64();

      JsonObject jsonSim;
      jsonSim["No"] = nPicId;
      jsonSim["whitSendLen"] = img64.size();
      jsonSim["whiteData"] = img64;

      printf("===>Img:%d, len:%d\n", nPicId, img64.size());

      QByteArray data = QJson::serialize(jsonSim);

      gSimRetMap[nPicId] = data;
    }
  } else if (!sAlgRetRice.bErroImg &&
             (sAlgRetRice.bWhitePlastic || sAlgRetRice.bTransPlastic)) {
    sAlgRetRice.bWhiteRice = sAlgRetRice.bWhitePlastic;
    sAlgRetRice.bTransparnet = sAlgRetRice.bTransPlastic;

    //! 塑料粒子白度
    double fNGray = 0.0;
    float whiteness = m_quectel[MODEL_FG]->MyClsHTGray(sAlgRetRice.RGBMat,
                                                       sAlgRetRice, fNGray, 1);
    sAlgRetRice.fTransparnetGray = whiteness;
    sAlgRetRice.fNGray = fNGray;
    sAlgRetRice.bCalWhiteDegree = true;
  }

  if (!gParams.bSimulate) {
    //! 发送识别信息
    _sendRicePicData(nPicId, sAlgRetRice);
  } else {
    //! 发送仿真信息
    //_sendRicePixData(nPicId, sAlgRetRice);
  }
}

// 大米物料下，塑料粒子模式
// void MyProcess::_inferPlastic(int nPicId, Mat &img, Mat &infra_img)
//{
//    gParams.strAlgRice.bErrorNotWhite = false;
//    structAlgRet     sAlgRet;

//    structAlgRetRice sAlgRetRice;

//    sAlgRetRice.bImg1 = cv::Mat::zeros(128, 128, CV_8UC3);
//    sAlgRetRice.bImg2 = cv::Mat::zeros(128, 128, CV_8UC3);
//    sAlgRetRice.bImg3 = cv::Mat::zeros(128, 128, CV_8UC3);
//    sAlgRetRice.singleMat = cv::Mat::zeros(128, 128, CV_8UC3);
//    sAlgRetRice.segInputMat = cv::Mat::zeros(128, 512, CV_8UC3);

//    //! 分类前处理
//    m_quectel[MODEL_PLASTIC]->preProcessMYFVA2(img, infra_img, sAlgRet,
//    gParams.strAlgRice, sAlgRetRice);

//    //! 分类
//    m_quectel[MODEL_PLASTIC]->prepareImgData(sAlgRetRice.InfraMat);
//    m_quectel[MODEL_PLASTIC]->doInference();

//    std::vector<BBox> vBBox;
//    if(gParams.nModelOutputType[MODEL_PLASTIC] ==  MODEL_OUT_BOX)
//        m_quectel[MODEL_PLASTIC]->requestBoxResults(vBBox);
//    else
//        m_quectel[MODEL_PLASTIC]->requestMatResults();

//    //! A2分类后处理，塑料粒子：0-白，1-透明
//    int label =
//    m_quectel[MODEL_PLASTIC]->filterForMfvA3GetGenericClsResult(vBBox);

//    if (!sAlgRetRice.bErroImg){
//        sAlgRetRice.bWhiteRice = (0 == label);
//        sAlgRetRice.bTransparnet = (1 == label);

//        //! 塑料粒子白度
//        double fNGray= 0.0;
//        float whiteness =
//        m_quectel[MODEL_PLASTIC]->MyClsHTGray(sAlgRetRice.RGBMat,
//                                                                sAlgRetRice,
//                                                                fNGray,
//                                                                1);
//        sAlgRetRice.fTransparnetGray = whiteness;
//        sAlgRetRice.fNGray = fNGray;
//        sAlgRetRice.bCalWhiteDegree = true;

//        _sendRicePicData(nPicId, sAlgRetRice);
//    }
//}

void MyProcess::_inferPaddy(int nPicId, Mat &img, Mat &infra_img)
{
  //! 糙米、稻谷
  structAlgRet sAlgRet;
  structAlgRetRice sAlgRetRice;

  sAlgRetRice.bImg1 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.bImg2 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.bImg3 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.singleMat = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.segInputMat = cv::Mat::zeros(128, 512, CV_8UC3);

  //! 分类前处理
  m_quectel[MODEL_DG]->preProcessMYFVA2(img, infra_img, sAlgRet,
                                        gParams.strAlgRice, sAlgRetRice);

  //! 分类
#if 0
    m_quectel[MODEL_DG]->prepareImgData(sAlgRetRice.singleMat);
    m_quectel[MODEL_DG]->doInference();
    
    if(gParams.nModelOutputType[MODEL_DG] ==  MODEL_OUT_BOX)
        m_quectel[MODEL_DG]->requestBoxResults(vBBox);
    else
        m_quectel[MODEL_DG]->requestMatResults();
#else
  //! 稻谷通过检测
  std::vector<BBox> vBBox;
  std::vector<BBox> DetBBox;
  m_quectel[MODEL_DG]->prepareImgData(sAlgRetRice.RGBMat);
  m_quectel[MODEL_DG]->doInference();

  if (gParams.nModelOutputType[MODEL_DG] == MODEL_OUT_BOX)
    m_quectel[MODEL_DG]->requestBoxResults(DetBBox);
  else
    m_quectel[MODEL_DG]->requestMatResults();
#endif

  m_quectel[MODEL_DG]->filterForMyfvA2PaddyClsResult(
      sAlgRetRice.RGBMat, vBBox, DetBBox, sAlgRetRice, gParams.strAlgBrown,
      sAlgRet);

  if (sAlgRet.PureVarity ||
      (gParams.sPaddyArith.LightGreen && sAlgRet.LightGreenPaddy) ||
      (gParams.sPaddyArith.DeepGreen && sAlgRet.DeepGreenPaddy) ||
      (gParams.sPaddyArith.Mutant && sAlgRet.MutantContant)) {
    //! 稻谷品种分类
    std::vector<BBox> vPaddyBoxes;

    if (VARIETY_MODEL_NNN == m_nVarietyModel)
      m_quectel[MODEL_DG_VARIETY]->prepareImgData(sAlgRetRice.InfraMat);
    else
      m_quectel[MODEL_DG_VARIETY]->prepareImgData(sAlgRetRice.RGNMat);

    m_quectel[MODEL_DG_VARIETY]->doInference();

    if (gParams.nModelOutputType[MODEL_DG_VARIETY] == MODEL_OUT_BOX)
      m_quectel[MODEL_DG_VARIETY]->requestBoxResults(vPaddyBoxes);
    else
      m_quectel[MODEL_DG_VARIETY]->requestMatResults();

    //! 稻谷分类后处理
    m_quectel[MODEL_DG_VARIETY]->filterForMyfvA2PaddyVarityResult(
        vPaddyBoxes, sAlgRetRice, sAlgRet);

    //! 根据界面稻谷品种使能信息重新查找得分最大的品种索引
    float fprob = 0.0;
    int nLabel = -1;
    for (std::size_t i = 0;
         i < vPaddyBoxes.size() && i < gParams.sPaddyArith.vPaddyEn.size();
         ++i) {
      BBox box = vPaddyBoxes[i];
      if (nLabel == -1 && gParams.sPaddyArith.vPaddyEn[i]) {
        fprob = box.prob;
        nLabel = box.label;
      }
      if (fprob < box.prob && gParams.sPaddyArith.vPaddyEn[i]) {
        fprob = box.prob;
        nLabel = box.label;
      }
    }
    if (nLabel != -1)
      sAlgRet.nPaddy_Label = nLabel;
  }

  sAlgRet.nArea = sAlgRetRice.nEveryRiceBestArea; /*! 当前米粒最佳角度面积 */
  sAlgRet.fHight = sAlgRetRice.fEveryRiceThickness; /*! 当前米粒的厚度 */
  sAlgRet.fLength = sAlgRetRice.fEveryRiceLength;   /*! 当前米粒的长度 */
  sAlgRet.fWidth = sAlgRetRice.fEveryRiceWidth;     /*! 当前米粒的宽度 */

  //! 发送识别信息
  _sendPicData(nPicId, sAlgRet);
}

/*!
 * bref: 杂粮通用推理函数
 */
void MyProcess::_inferCrop(int nPicId, Mat &img, Mat &infra_img)
{
  structAlgRet sAlgRet;
  structAlgRetRice sAlgRetRice;

  sAlgRetRice.bImg1 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.bImg2 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.bImg3 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.singleMat = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.segInputMat = cv::Mat::zeros(128, 512, CV_8UC3);

  //! 分类前处理
  m_quectel[MoDEL_CROP]->preProcessMYFVA2(img, infra_img, sAlgRet,
                                          gParams.strAlgRice, sAlgRetRice);

  //! 分类
#if 0
    m_quectel[MoDEL_CROP]->prepareImgData(sAlgRetRice.singleMat);
    m_quectel[MoDEL_CROP]->doInference();
    
    if(gParams.nModelOutputType[MoDEL_CROP] ==  MODEL_OUT_BOX)
        m_quectel[MoDEL_CROP]->requestBoxResults(vBBox);
    else
        m_quectel[MoDEL_CROP]->requestMatResults();
#else
  //! 稻谷通过检测
  std::vector<BBox> vBBox;
  std::vector<BBox> DetBBox;
  m_quectel[MoDEL_CROP]->prepareImgData(sAlgRetRice.RGBMat);
  m_quectel[MoDEL_CROP]->doInference();

  if (gParams.nModelOutputType[MoDEL_CROP] == MODEL_OUT_BOX)
    m_quectel[MoDEL_CROP]->requestBoxResults(DetBBox);
  else
    m_quectel[MoDEL_CROP]->requestMatResults();
#endif

  m_quectel[MoDEL_CROP]->filterForMyfvA2PaddyClsResult(
      sAlgRetRice.RGBMat, vBBox, DetBBox, sAlgRetRice, gParams.strAlgBrown,
      sAlgRet);

  if (sAlgRet.PureVarity ||
      (gParams.sPaddyArith.LightGreen && sAlgRet.LightGreenPaddy) ||
      (gParams.sPaddyArith.DeepGreen && sAlgRet.DeepGreenPaddy) ||
      (gParams.sPaddyArith.Mutant && sAlgRet.MutantContant)) {
    //! 稻谷品种分类
    std::vector<BBox> vPaddyBoxes;

    if (VARIETY_MODEL_NNN == m_nVarietyModel)
      m_quectel[MODEL_DG_VARIETY]->prepareImgData(sAlgRetRice.InfraMat);
    else
      m_quectel[MODEL_DG_VARIETY]->prepareImgData(sAlgRetRice.RGNMat);

    m_quectel[MODEL_DG_VARIETY]->doInference();

    if (gParams.nModelOutputType[MODEL_DG_VARIETY] == MODEL_OUT_BOX)
      m_quectel[MODEL_DG_VARIETY]->requestBoxResults(vPaddyBoxes);
    else
      m_quectel[MODEL_DG_VARIETY]->requestMatResults();

    //! 稻谷分类后处理
    m_quectel[MODEL_DG_VARIETY]->filterForMyfvA2PaddyVarityResult(
        vPaddyBoxes, sAlgRetRice, sAlgRet);

    //! 根据界面稻谷品种使能信息重新查找得分最大的品种索引
    float fprob = 0.0;
    int nLabel = -1;
    for (std::size_t i = 0;
         i < vPaddyBoxes.size() && i < gParams.sPaddyArith.vPaddyEn.size();
         ++i) {
      BBox box = vPaddyBoxes[i];
      if (nLabel == -1 && gParams.sPaddyArith.vPaddyEn[i]) {
        fprob = box.prob;
        nLabel = box.label;
      }
      if (fprob < box.prob && gParams.sPaddyArith.vPaddyEn[i]) {
        fprob = box.prob;
        nLabel = box.label;
      }
    }
    if (nLabel != -1)
      sAlgRet.nPaddy_Label = nLabel;
  }

  sAlgRet.nArea = sAlgRetRice.nEveryRiceBestArea; /*! 当前米粒最佳角度面积 */
  sAlgRet.fHight = sAlgRetRice.fEveryRiceThickness; /*! 当前米粒的厚度 */
  sAlgRet.fLength = sAlgRetRice.fEveryRiceLength;   /*! 当前米粒的长度 */
  sAlgRet.fWidth = sAlgRetRice.fEveryRiceWidth;     /*! 当前米粒的宽度 */

  //! 发送识别信息
  _sendPicData(nPicId, sAlgRet);
}

void MyProcess::_inferDemesticPaddy(int nPicId, Mat &img, Mat &infra_img)
{
  //! 糙米、稻谷
  structAlgRet sAlgRet;
  structAlgRetRice sAlgRetRice;

  sAlgRetRice.bImg1 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.bImg2 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.bImg3 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.singleMat = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.segInputMat = cv::Mat::zeros(128, 512, CV_8UC3);

  //! 分类前处理
  m_quectel[MODEL_DG]->preProcessMYFVA2(img, infra_img, sAlgRet,
                                        gParams.strAlgRice, sAlgRetRice);

  //! 分类
#if 0
    m_quectel[MODEL_DG]->prepareImgData(sAlgRetRice.singleMat);
    m_quectel[MODEL_DG]->doInference();

    if(gParams.nModelOutputType[MODEL_DG] ==  MODEL_OUT_BOX)
        m_quectel[MODEL_DG]->requestBoxResults(vBBox);
    else
        m_quectel[MODEL_DG]->requestMatResults();
#else
  //! 稻谷通过检测
  std::vector<BBox> vBBox;
  std::vector<BBox> DetBBox;
  m_quectel[MODEL_DG]->prepareImgData(sAlgRetRice.RGBMat);
  m_quectel[MODEL_DG]->doInference();

  if (gParams.nModelOutputType[MODEL_DG] == MODEL_OUT_BOX)
    m_quectel[MODEL_DG]->requestBoxResults(DetBBox);
  else
    m_quectel[MODEL_DG]->requestMatResults();
#endif

  m_quectel[MODEL_DG]->filterForDemesticPaddyClsResult(
      sAlgRetRice.RGBMat, DetBBox, sAlgRetRice, gParams.strAlgBrown, sAlgRet);

  if (sAlgRet.PureVarity || sAlgRet.DeepGreenPaddy || sAlgRet.Moldy_Paddy ||
      sAlgRet.ChangYa || sAlgRet.ZhongYa || sAlgRet.BaoYa ||
      sAlgRet.Black_Kernel || sAlgRet.BlackSpot || sAlgRet.Spiral) {
    //! 稻谷品种分类
    std::vector<BBox> vPaddyBoxes;

    if (VARIETY_MODEL_NNN == m_nVarietyModel)
      m_quectel[MODEL_DG_VARIETY]->prepareImgData(sAlgRetRice.InfraMat);
    else
      m_quectel[MODEL_DG_VARIETY]->prepareImgData(sAlgRetRice.soloRGNMat);

    m_quectel[MODEL_DG_VARIETY]->doInference();

    if (gParams.nModelOutputType[MODEL_DG_VARIETY] == MODEL_OUT_BOX)
      m_quectel[MODEL_DG_VARIETY]->requestBoxResults(vPaddyBoxes);
    else
      m_quectel[MODEL_DG_VARIETY]->requestMatResults();

    //! 稻谷分类后处理
    m_quectel[MODEL_DG_VARIETY]->filterForMyfvA2PaddyVarityResult(
        vPaddyBoxes, sAlgRetRice, sAlgRet);
  }

  sAlgRet.nArea = sAlgRetRice.nEveryRiceBestArea; /*! 当前米粒最佳角度面积 */
  sAlgRet.fHight = sAlgRetRice.fEveryRiceThickness; /*! 当前米粒的厚度 */
  sAlgRet.fLength = sAlgRetRice.fEveryRiceLength;   /*! 当前米粒的长度 */
  sAlgRet.fWidth = sAlgRetRice.fEveryRiceWidth;     /*! 当前米粒的宽度 */

  //! 发送识别信息
  _sendDemesticPaddyData(nPicId, sAlgRet);
}

void MyProcess::_inferBrown(int nPicId, Mat &img, Mat &infra_img)
{
  //! 糙米、稻谷
  structAlgRet sAlgRet;
  structAlgRetRice sAlgRetRice;

  sAlgRetRice.bImg1 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.bImg2 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.bImg3 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.singleMat = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.segInputMat = cv::Mat::zeros(128, 512, CV_8UC3);

  //! 分类前处理
  m_quectel[MODEL_BROWN]->preProcessMYFVA2(img, infra_img, sAlgRet,
                                           gParams.strAlgRice, sAlgRetRice);

  //! 分类
  m_quectel[MODEL_BROWN]->prepareImgData(sAlgRetRice.singleMat);
  m_quectel[MODEL_BROWN]->doInference();

  std::vector<BBox> vBBox;
  if (gParams.nModelOutputType[MODEL_BROWN] == MODEL_OUT_BOX)
    m_quectel[MODEL_BROWN]->requestBoxResults(vBBox);
  else
    m_quectel[MODEL_BROWN]->requestMatResults();

  //! 糙米分类后处理
  double fWhiteThr = gParams.strAlgBrown.fWhiteThr;
  double fYellowThr = gParams.strAlgBrown.fYellowThr;
  double yellowRate = gParams.strAlgBrown.fYellowRate;
  int nBwsThr = gParams.strAlgBrown.nBwsThr;
  double fWhiteRate = gParams.strAlgBrown.fWhiteRate;

  if (MATERIAL_THAI_CARGO_RICE == gParams.nMatType) {
    fWhiteThr = gParams.strAlgRice.nSen[BELLY_WHITE];
    fYellowThr = gParams.strAlgRice.nSen[DARK_YELLOW];
    yellowRate = gParams.strAlgRice.fZGMYellowThr;
    nBwsThr = gParams.strAlgRice.nSen[SICKNESS];
  }

  bool bool_paddy = false;
  sAlgRet.nLabel = m_quectel[MODEL_BROWN]->filterForMyfvA2BrownCls(
      sAlgRetRice.RGBMat, vBBox, fWhiteThr, fWhiteRate, fYellowThr, yellowRate,
      nBwsThr, bool_paddy, sAlgRetRice, sAlgRet);

  sAlgRet.nArea = sAlgRetRice.nEveryRiceBestArea; /*! 当前米粒最佳角度面积 */
  sAlgRet.fHight = sAlgRetRice.fEveryRiceThickness; /*! 当前米粒的厚度 */
  sAlgRet.fLength = sAlgRetRice.fEveryRiceLength;   /*! 当前米粒的长度 */
  sAlgRet.fWidth = sAlgRetRice.fEveryRiceWidth;     /*! 当前米粒的宽度 */

  //! 发送识别信息
  _sendPicData(nPicId, sAlgRet);
}

void MyProcess::_inferMill(int nPicId, Mat &img, Mat &infra_img)
{
  structAlgRet sAlgRet;
  structAlgRetRice sAlgRetRice;

  sAlgRetRice.bImg1 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.bImg2 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.bImg3 = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.singleMat = cv::Mat::zeros(128, 128, CV_8UC3);
  sAlgRetRice.segInputMat = cv::Mat::zeros(128, 512, CV_8UC3);

  //! 分类前处理
  m_quectel[MODEL_MILL]->preProcessMYFVA2(img, infra_img, sAlgRet,
                                          gParams.strAlgRice, sAlgRetRice);

  //! 通过检测
  m_quectel[MODEL_MILL]->prepareImgData(sAlgRetRice.RGBMat);
  m_quectel[MODEL_MILL]->doInference();

  std::vector<BBox> vBBox;
  if (gParams.nModelOutputType[MODEL_MILL] == MODEL_OUT_BOX)
    m_quectel[MODEL_MILL]->requestBoxResults(vBBox);
  else
    m_quectel[MODEL_MILL]->requestMatResults();

  //! 分割
  MODEL_TYPE FGModel = MODEL_MILL_FG;
#ifdef USE_RICESG
  FGModel = MODEL_FG;
#endif

  if (MODEL_FG == FGModel)
    printf("Mill FG use rice fg\n");

  m_quectel[FGModel]->prepareImgData(sAlgRetRice.segInputMat.data);
  m_quectel[FGModel]->doInference();

  std::vector<BBox> vBBox_FG;
  Mat matRst;
  if (gParams.nModelOutputType[FGModel] == MODEL_OUT_BOX)
    m_quectel[FGModel]->requestBoxResults(vBBox_FG);
  else {
    matRst = m_quectel[FGModel]->requestMatResults();

    int nonZeroCount = cv::countNonZero(matRst);
    printf("Mill fg mat,not zero num:%d\n", nonZeroCount);
  }

  // int enum_classify = -1;
  // enum_classify = vBBox[0].label;

  //! 分类后处理
  m_quectel[MODEL_MILL]->filterForA2RollongRiceCls(sAlgRetRice.RGBMat, vBBox,
                                                   matRst, gParams.strAlgRice,
                                                   sAlgRetRice, sAlgRet);

  sAlgRet.nArea = sAlgRetRice.nEveryRiceBestArea; /*! 当前米粒最佳角度面积 */
  sAlgRet.fHight = sAlgRetRice.fEveryRiceThickness; /*! 当前米粒的厚度 */
  sAlgRet.fLength = sAlgRetRice.fEveryRiceLength;   /*! 当前米粒的长度 */
  sAlgRet.fWidth = sAlgRetRice.fEveryRiceWidth;     /*! 当前米粒的宽度 */

  //! 保存仿真信息
  //    Mat lpd       = sAlgRet.mat_lpd_dst_img/255*4;
  //    Mat tmp = lpd;

  printf("before Save sim mat\n");
  Mat white = sAlgRet.mat_white_dst_img / 255;
  Mat lesion = sAlgRet.mat_lesion_dst_img / 255 * 2;
  Mat embroy = sAlgRet.mat_embroy_dst_img / 255 * 4;
  Mat line = sAlgRet.mat_line_dst_img / 255 * 8;
  Mat yellow = sAlgRet.mat_yellow_dst_img / 255 * 16;
  Mat light_yellow = sAlgRet.mat_ligthyellow_dst_img / 255 * 32;
  //        Mat dark_img    = sAlgRetRice.mat_dark_img/255*64;
  Mat lpd = sAlgRet.mat_lpd_dst_img / 255 * 64;

  Mat tmp = white + lesion + embroy + line + yellow + light_yellow + lpd;

  std::vector<int> param;
  param.push_back((IMWRITE_PNG_COMPRESSION));
  param.push_back(9);

  steady_clock::time_point b = steady_clock::now();

  std::vector<uchar> encodedData;
  bool bRet = cv::imencode(".png", tmp, encodedData, param);

  // 检查编码是否成功
  if (!bRet) {
    gFlow.saveInfo(QString("Failed to encode image:%1.").arg(nPicId));
  } else {
    QByteArray whiteArray(reinterpret_cast<const char *>(encodedData.data()),
                          static_cast<int>(encodedData.size()));
    QByteArray img64 = whiteArray.toBase64();

    JsonObject jsonSim;
    jsonSim["No"] = nPicId;
    jsonSim["whitSendLen"] = img64.size();
    jsonSim["whiteData"] = img64;

    printf("===>Img:%d, len:%d\n", nPicId, img64.size());

    QByteArray data = QJson::serialize(jsonSim);

    gSimRetMap[nPicId] = data;
  }

  //! 发送识别信息
  _sendMillData(nPicId, sAlgRet);
}

void MyProcess::sltStartImage() { _runTestQuectel(); }

/*!
 * \brief 运行测试程序-Quectel
 */
void MyProcess::_runTestQuectel()
{
#ifdef QUECTEL
  bool ok;
  QDir pngdir(QString("%1png/").arg(HOME));
  QFileInfoList list = pngdir.entryInfoList(QDir::Files);
  foreach (QFileInfo info, list) {
    QString name = info.absoluteFilePath();
    if (name.contains("infra_")) {
      continue;
    }

    int index = info.baseName().toInt(&ok, 10);
    _simulate(index);
  }
#endif
}

void MyProcess::sltSimulate()
{
  for (int i = 0; i < gParams.simList.size(); ++i) {
    _simulate(gParams.simList[i]);
  }

  gParams.bSimulate = false;
}

void MyProcess::_simulate(int index)
{
  if (gSimRetMap.find(index) == gSimRetMap.end()) {
    gFlow.printInfo(QString("Not find sim index:%1").arg(index));
    return;
  }

  QByteArray data = gSimRetMap[index];
  QByteArray pkt = gFlow.packetData(MODULE_SOC, 0x00, CMD_SIM_DATA, data);
  _sendUdpUsbData(pkt);
  gFlow.msleep(10);
  return;

  QString name = QString("%1png/%2.png").arg(HOME).arg(index);
  QString infra_name = QString("%1png/infra_%2.png").arg(HOME).arg(index);

  QFile file(name);
  QFile infra_file(infra_name);
  if (!file.exists() || !infra_file.exists())
    return;

  Mat img = imread(name.toLocal8Bit().constData());
  cvtColor(img, img, cv::COLOR_BGR2RGB);
  Mat infra_img = imread(infra_name.toLocal8Bit().constData());
  cvtColor(infra_img, infra_img, cv::COLOR_BGR2RGB);

  _inferQuectel(index, img, infra_img);
}

/*!
 * \brief 发送结果数据
 * \param nPicId
 */
void MyProcess::_sendMillData(int nPicId, structAlgRet &strAlgRet)
{
  bool bws = false;
  if (SCENE_SORT == gParams.nScene)
    bws = strAlgRet.cmbws;
  else {
    if (MATERIAL_PADDY == gParams.nMatType ||
        MATERIAL_THAI_PADDY == gParams.nMatType ||
        MATERIAL_BROWN == gParams.nMatType ||
        MATERIAL_THAI_CARGO_RICE == gParams.nMatType)
      bws = strAlgRet.cmbws;
    else
      bws = strAlgRet.hmbws;
  }

  QByteArray data;
  data.resize(48);
  data.fill(0);

  data[0] = nPicId / 256; //! 命令序号
  data[1] = nPicId % 256;
  data[2] = strAlgRet.nLabel;
  data[3] = (int)strAlgRet.fLength;
  data[4] = (int)strAlgRet.fWidth;
  data[5] = (int)strAlgRet.fHight;
  data[6] = strAlgRet.line_label ? 1 : 0;
  data[7] = strAlgRet.embroy_label ? 1 : 0;
  data[8] = (int)strAlgRet.fColorRate / 256;
  data[9] = (int)strAlgRet.fColorRate % 256;
  data[10] = strAlgRet.nPaddy_Label;
  data[11] = strAlgRet.nArea / 256;
  data[12] = strAlgRet.nArea % 256;
  data[13] = strAlgRet.line_area / 256;
  data[14] = strAlgRet.line_area % 256;
  data[15] = strAlgRet.tmh ? 1 : 0;
  data[16] = bws ? 1 : 0;
  data[17] = strAlgRet.nHDArea / 256;
  data[18] = strAlgRet.nHDArea % 256;
  data[20] = (int)strAlgRet.best_area / 256;
  data[21] = (int)strAlgRet.best_area % 256;
  data[22] = (int)strAlgRet.best_length / 256;
  data[23] = (int)strAlgRet.best_length % 256;
  data[24] = strAlgRet.embroy_area / 256;
  data[25] = strAlgRet.embroy_area % 256;

  data[26] = (int)strAlgRet.embroy_gray / 256;
  data[27] = (int)strAlgRet.embroy_gray % 256;

  data[28] = (int)strAlgRet.nLPDRegArea / 256;
  data[29] = (int)strAlgRet.nLPDRegArea % 256;

  data[30] = (int)strAlgRet.nLPDArea / 256;
  data[31] = (int)strAlgRet.nLPDArea % 256;

  data[32] = (int)strAlgRet.fYellowDegree;

  data[33] = strAlgRet.lesion_label ? 1 : 0;     // 病斑
  data[34] = strAlgRet.white_label ? 1 : 0;      // 白
  data[35] = strAlgRet.bPstWhit ? 1 : 0;         // 姿态异常白
  data[36] = strAlgRet.bYellowRice ? 1 : 0;      // 深黄
  data[37] = strAlgRet.bLightYellowRice ? 1 : 0; // 浅黄

  data[38] = (int)strAlgRet.lesion_gray / 256;
  data[39] = (int)strAlgRet.lesion_gray % 256;
  data[40] = (int)strAlgRet.lesion_area / 256;
  data[41] = (int)strAlgRet.lesion_area % 256;

  data[42] = (int)strAlgRet.white_gray / 256;
  data[43] = (int)strAlgRet.white_gray % 256;
  data[44] = (int)strAlgRet.white_area / 256;
  data[45] = (int)strAlgRet.white_area % 256;

  int tmpWhiteRate = strAlgRet.fWhiteRate * 10000;
  data[46] = (int)tmpWhiteRate / 256;
  data[47] = (int)tmpWhiteRate % 256;

  bool bBufferFull = false;
  int diff = qAbs(gParams.nImgNum - nPicId);
  if (gParams.nImgNum > nPicId && diff > BUFFER_SIZE - 200) {
    bBufferFull = true;
  }
  data[19] = bBufferFull ? 1 : 0;

  QByteArray pkt = gFlow.packetData(MODULE_SOC, 0x00, CMD_EJ_DATA, data);
#if 0
    printf("W(%d): ", data.size());
    for (int i = 0; i < data.size(); i++) {
        printf("%02x ", (uchar)data[i]);
    }
    printf("\n");
    fflush(0);
#endif

  _sendUdpUsbData(pkt);
}

void MyProcess::_sendDemesticPaddyData(int nPicId, structAlgRet &strAlgRet)
{
  QByteArray data;
  data.resize(25);
  data.fill(0);

  data[0] = nPicId / 256; //! 命令序号
  data[1] = nPicId % 256;
  data[2] = strAlgRet.nLabel;
  data[3] = (int)strAlgRet.fLength;
  data[4] = (int)strAlgRet.fWidth;
  data[5] = (int)strAlgRet.fHight;
  data[6] = strAlgRet.nPaddy_Label;
  data[7] = strAlgRet.nArea / 256;
  data[8] = strAlgRet.nArea % 256;
  data[9] = strAlgRet.Contaminant ? 1 : 0;
  data[10] = strAlgRet.Moldy_Paddy ? 1 : 0;
  data[11] = strAlgRet.ChangYa ? 1 : 0;
  data[12] = strAlgRet.ZhongYa ? 1 : 0;
  data[13] = strAlgRet.BaoYa ? 1 : 0;
  data[14] = strAlgRet.Immature ? 1 : 0;
  data[15] = strAlgRet.PureVarity ? 1 : 0;
  data[16] = strAlgRet.bErroImg ? 1 : 0;
  data[17] = strAlgRet.cm_label ? 1 : 0;
  data[18] = strAlgRet.DeepGreenPaddy ? 1 : 0;
  data[20] = strAlgRet.Black_Kernel ? 1 : 0;
  data[21] = strAlgRet.BlackSpot ? 1 : 0;
  data[22] = strAlgRet.Spiral ? 1 : 0;
  data[23] = strAlgRet.redcm_label ? 1 : 0;
  data[24] = strAlgRet.brokencm_label ? 1 : 0;
  data[25] = strAlgRet.brokenredcm_label ? 1 : 0;

  bool bBufferFull = false;
  int diff = qAbs(gParams.nImgNum - nPicId);
  if (gParams.nImgNum > nPicId && diff > BUFFER_SIZE - 200) {
    bBufferFull = true;
  }
  data[19] = bBufferFull ? 1 : 0;

  QByteArray pkt = gFlow.packetData(MODULE_SOC, 0x00, CMD_EJ_DATA, data);
#if 0
    printf("W(%d): ", data.size());
    for (int i = 0; i < data.size(); i++) {
        printf("%02x ", (uchar)data[i]);
    }
    printf("\n");
    fflush(0);
#endif

  _sendUdpUsbData(pkt);
}

/*!
 * \brief 发送结果数据
 * \param nPicId
 */
void MyProcess::_sendPicData(int nPicId, structAlgRet &strAlgRet)
{
  bool bws = false;
  if (SCENE_SORT == gParams.nScene)
    bws = strAlgRet.cmbws;
  else {
    if (MATERIAL_PADDY == gParams.nMatType ||
        MATERIAL_THAI_PADDY == gParams.nMatType ||
        MATERIAL_BROWN == gParams.nMatType ||
        MATERIAL_THAI_CARGO_RICE == gParams.nMatType)
      bws = strAlgRet.cmbws;
    else
      bws = strAlgRet.hmbws;
  }

  QByteArray data;
  data.resize(55);
  data.fill(0);

  data[0] = nPicId / 256; //! 命令序号
  data[1] = nPicId % 256;
  data[2] = strAlgRet.nLabel;
  data[3] = (int)strAlgRet.fLength;
  data[4] = (int)strAlgRet.fWidth;
  data[5] = (int)strAlgRet.fHight;
  data[6] = strAlgRet.line_label ? 1 : 0;
  data[7] = strAlgRet.embroy_label ? 1 : 0;
  data[8] = (int)strAlgRet.fColorRate / 256;
  data[9] = (int)strAlgRet.fColorRate % 256;
  data[10] = strAlgRet.nPaddy_Label;
  data[11] = strAlgRet.nArea / 256;
  data[12] = strAlgRet.nArea % 256;
  data[13] = strAlgRet.line_area / 256;
  data[14] = strAlgRet.line_area % 256;
  data[15] = strAlgRet.tmh ? 1 : 0;
  data[16] = bws ? 1 : 0;
  data[17] = strAlgRet.nHDArea / 256;
  data[18] = strAlgRet.nHDArea % 256;
  data[20] = (int)strAlgRet.best_area / 256;
  data[21] = (int)strAlgRet.best_area % 256;
  data[22] = (int)strAlgRet.best_length / 256;
  data[23] = (int)strAlgRet.best_length % 256;
  data[24] = strAlgRet.embroy_area / 256;
  data[25] = strAlgRet.embroy_area % 256;

  data[26] = (int)strAlgRet.embroy_gray / 256;
  data[27] = (int)strAlgRet.embroy_gray % 256;

  data[28] = (int)strAlgRet.nLPDRegArea / 256;
  data[29] = (int)strAlgRet.nLPDRegArea % 256;

  data[30] = (int)strAlgRet.nLPDArea / 256;
  data[31] = (int)strAlgRet.nLPDArea % 256;

  data[32] = (int)strAlgRet.nBwsArea / 256;
  data[33] = (int)strAlgRet.nBwsArea % 256;

  data[34] = (int)strAlgRet.fWhiteRate * 100 / 256;
  data[35] = (int)strAlgRet.fWhiteRate * 100 % 256;

  data[36] = strAlgRet.bYellowRice ? 1 : 0;

  data[37] = strAlgRet.Black_Kernel ? 1 : 0;
  data[38] = strAlgRet.BlackSpot ? 1 : 0;
  data[39] = strAlgRet.Contaminant ? 1 : 0;
  data[40] = strAlgRet.DeepGreenPaddy ? 1 : 0;
  data[41] = strAlgRet.LightGreenPaddy ? 1 : 0;
  data[42] = strAlgRet.FailedKernel ? 1 : 0;
  data[43] = strAlgRet.Immature ? 1 : 0;
  data[44] = strAlgRet.Spiral ? 1 : 0;
  data[45] = strAlgRet.PureVarity ? 1 : 0;
  data[46] = strAlgRet.bErroImg ? 1 : 0;
  data[47] = strAlgRet.cm_label ? 1 : 0;
  data[48] = strAlgRet.MutantContant ? 1 : 0;
  data[49] = (int)(strAlgRet.fBrownYellowAreaRate * 100) / 256;
  data[50] = (int)(strAlgRet.fBrownYellowAreaRate * 100) % 256;
  data[51] = (int)(strAlgRet.fRedNess * 10000) / 256;
  data[52] = (int)(strAlgRet.fRedNess * 10000) % 256;
  data[53] = (int)(strAlgRet.fGreenNess * 10000) / 256;
  data[54] = (int)(strAlgRet.fGreenNess * 10000) % 256;

  bool bBufferFull = false;
  int diff = qAbs(gParams.nImgNum - nPicId);
  if (gParams.nImgNum > nPicId && diff > BUFFER_SIZE - 200) {
    bBufferFull = true;
  }
  data[19] = bBufferFull ? 1 : 0;

  QByteArray pkt = gFlow.packetData(MODULE_SOC, 0x00, CMD_EJ_DATA, data);
#if 0
    printf("W(%d): ", data.size());
    for (int i = 0; i < data.size(); i++) {
        printf("%02x ", (uchar)data[i]);
    }
    printf("\n");
    fflush(0);
#endif

  _sendUdpUsbData(pkt);
}

/*!
 * \brief 发送大米结果数据
 * \param nPicId
 */
void MyProcess::_sendRicePicData(int nPicId, structAlgRetRice &sAlgRetRice)
{
  JsonObject json;
  char tmp[30];

  json["No"] = nPicId;
  /*! 输出米样类别标签 */
  json["bPaddyRice"] = sAlgRetRice.bPaddyRice; /*! 稻谷标志 */
  //    json["bHoleWhiteRice"] = sAlgRetRice.bHoleWhiteRice; /*! 整白米标志 */
  //    json["bCoreWhiteRice"] = sAlgRetRice.bCoreWhiteRice; /*! 芯白米标志 */
  json["bBrokenRice"] = sAlgRetRice.bBrokenRice; /*! 碎米标志 */
  //    json["bSBrokenRice"] = sAlgRetRice.bSBrokenRice;     /*! 小碎米标志 */
  json["bMixedUpRice"] = sAlgRetRice.bMixedUpRice;       /*! 互混米标志 */
  json["bStoneOtherKind"] = sAlgRetRice.bStoneOtherKind; /*! 其它垩杂标志 */
  json["bErroImg"] = sAlgRetRice.bErroImg;               /*! 异常标志 */
  json["bPosture"] = sAlgRetRice.bPosture;   /*! 姿态异常标志 */
  json["bHoleRice"] = sAlgRetRice.bHoleRice; /*! 整米标志 */
  json["bImcompleteRice"] = sAlgRetRice.bImcompleteRice; /*! 米尖破损标志 */
  json["bBrannyRice"] = sAlgRetRice.bBrannyRice;         /*! 带糠米标志 */
  json["bDarkRice"] = sAlgRetRice.bDarkRice;             /*! 暗米标志 */
  json["bEdgeWhiteRice"] = sAlgRetRice.bEdgeWhiteRice;   /*! 边白米标志 */
  //    json["bBlackHeadRice"] = sAlgRetRice.bBlackHeadRice; /*! 黑头米标志 */
  json["bDeepDarkRice"] = sAlgRetRice.bDeepDarkRice; /*! 重度暗米标志 */
  json["bMildDarkRice"] = sAlgRetRice.bMildDarkRice; /*! 轻度暗米标志 */
  json["bPstWhite"] = sAlgRetRice.bPstWhit; /*! 姿态异常的米被抛掉的白米 */
  json["bCalWhiteDegree"] = sAlgRetRice.bCalWhiteDegree;
  //    sprintf(tmp, "%lf", sAlgRetRice.fDarkImgRate);
  //    json["fDarkImgRate"] = tmp;                          /*! 暗米占比 */
  json["bRedRice"] = sAlgRetRice.bRedRice;       /*! 美国大米红粒米 */
  json["bBroRedRice"] = sAlgRetRice.bBroRedRice; /*! 美国大米碎红米 */
  json["bDeformedRice"] = sAlgRetRice.bDeformedRice; /*! 畸形米，泰国加 */
  json["bBrokenBrownRice"] = sAlgRetRice.bBrokenBrownRice; /*! 碎糙米，角山加 */
  json["bWholeBrownRice"] = sAlgRetRice.bWholeBrownRice; /*! 整糙米，角山加 */

  sprintf(tmp, "%lf", sAlgRetRice.fRiceGray);
  json["fRiceGray"] = tmp; /*! 当前米(含碎米)白度 */
  json["bCalRiceWhiteDegree"] = sAlgRetRice.bCalRiceWhiteDegree;

  // 蒸谷米
  if (MATERIAL_THAI_PARBOILED_RICE == gParams.nMatType ||
      MATERIAL_STEAM_RICE == gParams.nMatType) {
    json["bKaoHuRice"] = sAlgRetRice.bKaoHuRice; // 烤糊粒（或黑粒米）
    json["bHeiBanRice"] = sAlgRetRice.bHeiBanRice; // 黑斑米、黑点米
    json["bHeiDianRice"] = sAlgRetRice.bHeiDianRice;
    json["bZongRice"] = sAlgRetRice.bZongRice;             // 红粒米
    json["bHoneyRice"] = sAlgRetRice.bHoneyRice;           // 蜜蜡米
    json["bLightHoneyRice"] = sAlgRetRice.bLightHoneyRice; // 浅蜜蜡米
    json["bHongXianRice"] = sAlgRetRice.bHongXianRice;     // 背线
    json["bHeiXianRice"] = sAlgRetRice.bHeiXianRice;       // 黑线
    json["bDamagedRice"] = sAlgRetRice.bDamagedRice;       // 不完善
    json["bDarkYellowRice"] = sAlgRetRice.bDarkYellowRice; // 黄
    json["bTouSeRice"] = sAlgRetRice.bTouSeRice;           // 透色粒
    json["bZGMWhiteRice"] = sAlgRetRice.bZGMWhiteRice;     // 白
    sprintf(tmp, "%lf", sAlgRetRice.fHeiBanAreaRate);
    json["fHeiBanAreaRate"] = tmp; // 黑斑面积占比
    json["nHeiBanArea"] = sAlgRetRice.nHeiBanArea;
    sprintf(tmp, "%lf", sAlgRetRice.fZGMWhiteAreaRate);
    json["fZGMWhiteAreaRate"] = tmp; // 白面积占比
    sprintf(tmp, "%lf", sAlgRetRice.fZGMYellowAreaRate);
    json["fZGMYellowAreaRate"] = tmp; // 黄分级
    sprintf(tmp, "%lf", sAlgRetRice.fHongXianLength);
    json["fZGMHongXianLength"] = tmp; // 红线米长度
    sprintf(tmp, "%lf", sAlgRetRice.fHoneyRiceProb);
    json["fHoneyRiceProb"] = tmp; // 蜜蜡米得分
    sprintf(tmp, "%lf", sAlgRetRice.fHoneyRiceGray);
    json["fHoneyRiceGray"] = tmp; // 浅蜜蜡米灰度
    sprintf(tmp, "%lf", sAlgRetRice.fDamageRiceProb);
    json["fDamageRiceProb"] = tmp; // 不完善得分
    //    json["nHeiDianRiceArea"] = sAlgRetRice.nHeiDianRiceArea;
  } else {
    json["bTransparnet"] = sAlgRetRice.bTransparnet; /*! 透明米标志 */
    json["bLineRice"] = sAlgRetRice.bLineRice;       /*! 留皮米标志 */
    json["bLesionRice"] = sAlgRetRice.bLesionRice;   /*! 病斑米标志 */
    json["bEmbroyRice"] = sAlgRetRice.bEmbroyRice;   /*! 留胚米标志 */
    json["bYellowRice"] = sAlgRetRice.bYellowRice;   /*! 深黄粒米标志 */
    json["bLightYellowRice"] = sAlgRetRice.bLightYellowRice; /*! 浅黄粒米标志 */
    json["bWhiteRice"] = sAlgRetRice.bWhiteRice;             /*! 白米标志 */
    json["bRedLineRice"] = sAlgRetRice.bRedLineRice;     /*! 红背线标志 */
    json["bOtherLineRice"] = sAlgRetRice.bOtherLineRice; /*! 其它背线标志 */
    json["bWhitePlastic"] = sAlgRetRice.bWhitePlastic; /*! 白塑料粒子标志 */
    json["bTransPlastic"] = sAlgRetRice.bTransPlastic; /*! 透明塑料粒子标志 */

    /*! 分级信息（识别区域面积、识别区域长度、深浅划分、颜色划分） */
    json["nLesionArea"] =
        sAlgRetRice.nLesionArea; /*! 当前病斑米的识别区域面积 */
    json["nLesionGray"] = sAlgRetRice.nLesionGray; /*! 当前病斑米颜色的深浅 */
    json["nLineArea"] = sAlgRetRice.nLineArea; /*! 当前米粒背线识别区域面积 */
    sprintf(tmp, "%lf", sAlgRetRice.fLineLength);
    json["fLineLength"] = tmp;                 /*! 当前背线米的长度 */
    json["nLineGray"] = sAlgRetRice.nLineGray; /*! 当前背线米颜色的分级 */
    sprintf(tmp, "%lf", sAlgRetRice.fLineRBGray);
    json["fLineRBGray"] = tmp; /*! 当前背线米红蓝色差 */
    //    json["nWhiteDegreeArea"] = sAlgRetRice.nWhiteDegreeArea;       /*!
    //    当前白米计算垩白度的面积 */
    json["nWhiteArea"] = sAlgRetRice.nWhiteArea; /*! 当前白米的识别区域面积 */
    json["nWhiteGray"] = sAlgRetRice.nWhiteGray; /*! 当前米粒白的颜色深浅 */
    sprintf(tmp, "%lf", sAlgRetRice.fWhiteRate);
    json["fWhiteRate"] = tmp; /*! 当前米粒白区域面积占比 */
    json["nEmbroyArea"] =
        sAlgRetRice.nEmbroyArea; /*! 当前米粒留胚识别区域面积 */
    sprintf(tmp, "%lf", sAlgRetRice.nEmbroyGray);
    json["nEmbroyGray"] = tmp; /*! 当前米粒留胚的颜色深浅 */
    json["nEmbroyNum"] =
        sAlgRetRice.nEmbroyNum; /*! 当前米粒留胚识别的角度个数 */
    sprintf(tmp, "%lf", sAlgRetRice.fYellowDegree);
    json["fYellowDegree"] = tmp; /*! 当前黄粒米的黄度值 */
  }

  json["bPaddyError"] = sAlgRetRice.bPaddyError;
  json["bImpurityError"] = sAlgRetRice.bImpurityError;

  /*! 输出每一粒米的面积、体积相关信息 */
  json["nEveryRiceMaxArea"] =
      sAlgRetRice.nEveryRiceMaxArea; /*! 当前米粒最大面积 */
  json["nEveryRiceAveArea"] =
      sAlgRetRice.nEveryRiceAveArea; /*! 当前米粒平均面积 */
  json["nEveryRiceBestArea"] =
      sAlgRetRice.nEveryRiceBestArea; /*! 当前米粒最佳角度面积 */
  sprintf(tmp, "%lf", sAlgRetRice.fEveryRiceVolume);
  json["fEveryRiceVolume"] = tmp; /*! 当前米粒的体积 */
  sprintf(tmp, "%lf", sAlgRetRice.fEveryRiceLength);
  json["fEveryRiceLength"] = tmp; /*! 当前米粒的长度 */
  sprintf(tmp, "%lf", sAlgRetRice.fEveryRiceWidth);
  json["fEveryRiceWidth"] = tmp; /*! 当前米粒的宽度 */
  sprintf(tmp, "%lf", sAlgRetRice.fEveryRiceWHRate);
  json["fEveryRiceWHRate"] = tmp; /*! 当前米粒的长宽比 */
  sprintf(tmp, "%lf", sAlgRetRice.fEveryRiceThickness);
  json["fEveryRiceThickness"] = tmp; /*! 当前米粒的厚度 */

  json["nEveryRiceDegreeArea"] =
      sAlgRetRice.nEveryRiceDegreeArea; /*! 当前白米计算垩白度的面积 */
  sprintf(tmp, "%lf", sAlgRetRice.fTransparnetGray);
  json["nTransparnetGray"] = tmp; /*! 当前透明米亮度 */
  sprintf(tmp, "%lf", sAlgRetRice.fNGray);
  json["NGray"] = tmp; /*! 当前米N均值 */
  sprintf(tmp, "%lf", sAlgRetRice.fl);
  json["fl"] = tmp; /*! 当前米l均值 */
  sprintf(tmp, "%lf", sAlgRetRice.fb);
  json["fb"] = tmp; /*! 当前米b均值 */

  bool bBufferFull = false;
  int diff = qAbs(gParams.nImgNum - nPicId);
  if (gParams.nImgNum > nPicId && diff > BUFFER_SIZE - 200) {
    bBufferFull = true;
  }
  json["bBufferFull"] = bBufferFull;

  QByteArray data = QJson::serialize(json);
  printf("Ret:%s\n", data.toStdString().data());
  fflush(0);

  QByteArray pkt = gFlow.packetData(MODULE_SOC, 0x00, CMD_EJ_DATA, data);
//    gFlow.saveInfo(QString("image:%1.len%2").arg(nPicId).arg(pkt.size()));
#if 0
    printf("W(%d): ", pkt.size());
    int nSize = pkt.size() > 50? 50: pkt.size();
    for (int i = 0; i < nSize; i++) {
        printf("%02x ", (uchar)pkt[i]);
    }
    printf("\n");
    fflush(0);
#endif
  _sendUdpUsbData(pkt);
}

void MyProcess::_preparePixData(int nPicId, QList<strPixel> &list, QString key)
{
  char value[30];
  int sendCount = 1;
  for (int i = 0; i < sendCount; ++i) {
    JsonObject json;
    json["No"] = nPicId;
    int jsonlen = 0;
    for (int j = 0; j < list.size(); ++j) {
      int index = i * list.size() + j;
      if (index < list.size()) {
        QString key = QString("%1").arg(j);
        sprintf(value, "%d,%d", list[index].nX, list[index].nY);
        json[key] = value;
        ++jsonlen;
      }
    }
    if (jsonlen > 0) {
      json[key] = jsonlen;
      QByteArray data = QJson::serialize(json);
      printf("Ret: size %d\n", data.size());
      fflush(0);
      QByteArray pkt = gFlow.packetData(MODULE_SOC, 0x00, CMD_SIM_DATA, data);
      _sendUdpUsbData(pkt);
      gFlow.msleep(10);
    }
  }
}

/*!
 * \brief 清空耗时统计
 */
void MyProcess::_clearStatisticTime()
{
  nTotal = 0;
  fTimePreTotal = 0.0;
  fTimeInferTotal = 0.0;
  fTimeEjectTotal = 0.0;
}

/*!
 * \brief 记录耗时
 */
void MyProcess::_statisticTime()
{
  float fTimeInfer =
      (duration_cast<duration<double>>(gParams.tInfer - gParams.tPre)).count() *
      1000;
  gFlow.printInfo(QString("Infer = %1 ms").arg(fTimeInfer));
}

void MyProcess::_sendUdpUsbData(QByteArray &pkt)
{
  emit sigSendUsbData(pkt.data(), pkt.size());
}

void MyProcess::_prepareSaveFPGABadData()
{
#if SAVE_FPGA_BAD_POINT
  for (int n = 0; n < 5; n++) {
    if (gParams.bBdDataReady) {
      memcpy(gBuffer.pSaveBadData[0], gBuffer.pDataUpload_bad[0],
             gParams.nImgBadDataSize);
      break;
    }
    gFlow.msleep(1);
  }
  gParams.bBdDataReady = false;
#endif
}

int MyProcess::_prepareSaveRawData()
{
  if (!gParams.bOpeFree) {
    gParams.bGpuFree = true;
    return -1;
  }

  for (int i = 0; i < gParams.nCamNum; i++) {
    //        memcpy(gBuffer.pSaveRawData[i], gBuffer.pDataUpload_Quectel[i],
    //        gParams.nImgSize);
    _prepareSaveFPGABadData();
  }
  gParams.bOpeFree = false;
  return 0;
}

bool MyProcess::_prepareSaveLabelData()
{
  if (gParams.bOpeFree) {
    //        for (int i = 0; i < gParams.nCamNum; i++) {
    //            memcpy(gBuffer.pSaveRawData[i],
    //            gBuffer.pDataUpload_Quectel[i], gParams.nImgSize);
    //        }
    gParams.bOpeFree = false;
    return true;
  } else {
    return false;
  }
}

int MyProcess::_saveLabelDrawResult()
{
  int nSaveFlag = 0;
  int Qus = 2 * gParams.nFPGABadDataR;
  for (int i = 0; i < gParams.nCamNum; i++) {
    for (int y = 1; y < gParams.nImgHei / Qus - 1; y++) {
      for (int x = 1; x < gParams.nImgWid / Qus; x++) {
        uchar cLabel = m_vDataOut[0][(y * gParams.resolution / Qus) + x];
        if (cLabel != 0) {
          uchar cLeft = m_vDataOut[0][(y * gParams.resolution / Qus) + (x - 1)];
          uchar cRight =
              m_vDataOut[0][(y * gParams.resolution / Qus) + (x + 1)];
          uchar cUp = m_vDataOut[0][((y + 1) * gParams.resolution / Qus) + x];
          uchar cDown = m_vDataOut[0][((y - 1) * gParams.resolution / Qus) + x];
          if (0 == cLeft || 0 == cRight || 0 == cUp || 0 == cDown) {
            int nOffset = Qus * y * gParams.resolution * gParams.pixelDepth +
                          Qus * x * gParams.pixelDepth;
            //                        gBuffer.pSaveRawData[i][nOffset + COLOR_R]
            //                        = 255; gBuffer.pSaveRawData[i][nOffset +
            //                        COLOR_G] = 0;
            //                        gBuffer.pSaveRawData[i][nOffset + COLOR_B]
            //                        = 0;
            nSaveFlag = 1;
            // qDebug("label: %d, x: %d, y: %d", cLabel, x, y);
          }
        }
      }
    }
  }
  return nSaveFlag;
}

QVector<struMaterial> MyProcess::rmRepeatMaterial(QVector<struMaterial> args)
{
  QVector<struMaterial> result;
  result.clear();
  int size = args.isEmpty() ? 0 : args.size();
  for (int i = 0; i < size; i++) {
    struMaterial orimat = args.at(i);
    bool isNew = true;
    int j = 0;
    for (; j < result.size(); j++) {
      struMaterial cmpMat = result.at(j);
      if (isRepeatMaterial(orimat, cmpMat, OVERLAP_RATIO_CUR)) {
        isNew = false;
        if (cmpMat.fCons > orimat.fCons) {
          orimat = cmpMat;
        }
        break;
      }
    }
    if (isNew) {
      result.append(orimat);
    } else {
      result.replace(j, orimat);
    }
  }
  return result;
}

/*!
 * \brief MyProcess::isRepeatMaterial
 * \param rect1
 * \param rect2
 * \param ratio repeat ratio(*100)
 * \return true: is repeat; false: not repeat
 */
bool MyProcess::isRepeatMaterial(const struMaterial &rect1,
                                 const struMaterial &rect2, int ratio)
{
  bool result = false;
  QRect overlap = rect1.rect.intersected(rect2.rect);
  if (overlap.width() > 0) {
    int nAreaOverlap = overlap.width() * overlap.height();
    int nArea1 = rect1.rect.width() * rect1.rect.height();
    int nArea2 = rect2.rect.width() * rect2.rect.height();

    if (nAreaOverlap * 100 / qMin(nArea1, nArea2) >= ratio) {
      result = true;
    }
  }

  return result;
}

template <typename T>
QVector<struMaterial> MyProcess::transferResultToCommon(std::vector<T> args1,
                                                        int platform)
{
  QVector<struMaterial> result;
  switch (platform) {
  case Nvidia:
    break;
  case Bitmain:
    break;
  case Rockchip:
    break;
  case SG:
    foreach (BBox item, args1) {
      struMaterial sm;
      sm.rect = QRect(item.cx, item.cy, item.bw, item.bh);
      sm.nLbl = item.label;
      sm.fCons = item.prob;
      result.append(sm);
    }
    break;
  default:
    break;
  }
  return result;
}
