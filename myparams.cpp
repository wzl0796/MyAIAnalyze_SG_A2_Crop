#include "myparams.h"
#include "ai_rk/lib/decrypt/include/DecryptModel.h"
#include "myflow.h"
#include <QDir>
#ifdef Q_OS_UNIX
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#endif

MyParams gParams;
Buffer gBuffer;
QMap<int, QByteArray> gSimRetMap;

/*!
 * \brief 系统命令调用函数
 * \param cmd
 * \return
 */
int SystemCmd(const char *cmd)
{
#ifdef Q_OS_UNIX
  int pid = 0;
  int status = 0;
  char *argv[4];
  extern char **environ;

  if (NULL == cmd) {
    return -1;
  }

  //    pid = __libc_fork();
  pid = vfork(); /* vfork() also works */
  if (pid < 0) {
    return -1;
  }
  if (0 == pid) { /* child process */
    argv[0] = "sh";
    argv[1] = "-c";
    argv[2] = (char *)cmd;
    argv[3] = NULL;

    execve("/bin/sh", argv,
           environ); /* execve() also an implementation of exec() */
    exit(127);
  }

  /* wait for child process to start */
  do {
    if (waitpid(pid, &status, 0) < 0) {
      if (errno == EINTR || errno == ECHILD) {
        return status;
      } else {
        return -1;
      }
    }
  } while (1);
#else
  system(cmd);
#endif

  return 0;
}

/*!
 * \brief 全局参数类
 */
MyParams::MyParams()
{
  nSaveType = SAVE_NONE;

  for (int i = 0; i < MAX_CAM; ++i) {
    nImgRcv[i] = 0;
    nDisplayNum[i] = 0;
  }
  nImgNum = 0;
  nImgInter = 0;
  bDiskIsFull = false;
  strDirLabelImg = QString("%1%2").arg(IMG_DIR).arg(
      QDateTime::currentDateTime().toString("yyyyMMdd"));
  memset(&gBuffer, 0, sizeof(gBuffer));

  nModelHeight = 0;
  nModelWidth = 0;
  for (int i = 0; i < MODEL_SUM; i++)
    nModelOutputType[i] = MODEL_OUT_BOX;
  sModelType = "Det";
  sModelLabels.clear();
  bFPGAEn = false;
  nBdCurRowId = 1;
  bBdDataReady = false;
  bSimulate = false;
  simList.clear();

  bStatisticEnable = true;
  memset(pLblNum, 0, sizeof(pLblNum));
  nGoodLabelId = -1;

  QString strDir = QString("%1png/").arg(HOME);
  if (!QDir(strDir).exists()) {
    QDir dir;
    dir.mkpath(strDir);
  }
}

/*!
 * \brief 初始化
 */
void MyParams::init()
{
  /** 获取板地址 */
  nBoardAddr = getAddr() & 0x7f;

  /** 全局参数 */
  QSettings settings(CNF_FILE, QSettings::IniFormat);

  //! 规避 Android libQt5Core.so.5.9.7 中 QVariant::toFloat()/toDouble()
  //! 触发 qnumeric_std_wrapper::__builtin_isfinite(double) 无限递归栈溢出的 Bug
  auto readDouble = [&settings](const QString &key, double defVal) -> double {
    if (!settings.contains(key)) {
      return defVal;
    }
    QByteArray ba = settings.value(key).toString().trimmed().toLatin1();
    if (ba.isEmpty()) {
      return defVal;
    }
    char *endPtr = nullptr;
    double val = strtod(ba.constData(), &endPtr);
    return (endPtr != ba.constData()) ? val : defVal;
  };
  auto readFloat = [&readDouble](const QString &key, float defVal) -> float {
    return static_cast<float>(readDouble(key, static_cast<double>(defVal)));
  };

  struModeInfos.id = (short)settings.value("currentModelId", 0).toInt();
  lookupModels(struModeInfos.id);
  printf("%s %d: Current model ID: %d\n", __FUNCTION__, __LINE__,
         struModeInfos.id);
  fflush(0);

  nCamNum = settings.value("cam_num", 1).toInt();
  for (int i = 0; i < MAX_CAM; i++) {
    sCam[i].nPxBegin =
        settings.value(QString("cam_pxbegin_%1").arg(i), 50).toInt();
    sCam[i].nPxEnd =
        settings.value(QString("cam_pxend_%1").arg(i), 450).toInt();
    sCam[i].nEjBegin =
        settings.value(QString("cam_ejbegin_%1").arg(i), 0).toInt();
    sCam[i].nEjEnd = settings.value(QString("cam_ejend_%1").arg(i), 59).toInt();
  }

  for (int n = 0; n < MAX_CAM; n++) {
    for (int i = 0; i < ARITH_MAX; i++) {
      sArith[n][i].bEn =
          settings.value(QString("arith_%1_%2_enable").arg(n).arg(i), true)
              .toBool();
      sArith[n][i].fCons =
          readFloat(QString("arith_%1_%2_cons").arg(n).arg(i), 0.01f);
      sArith[n][i].fResizeRatioW = readFloat(
          QString("arith_%1_%2_resize_ratio_width").arg(n).arg(i), 1.0f);
      sArith[n][i].fResizeRatioH = readFloat(
          QString("arith_%1_%2_resize_ratio_height").arg(n).arg(i), 1.0f);
      sArith[n][i].nFpgaDataBit =
          settings.value(QString("arith_%1_%2_fpga_bit").arg(n).arg(i), -1)
              .toInt();
      sArith[n][i].nPriority =
          settings.value(QString("arith_%1_%2_priority").arg(n).arg(i), 0)
              .toInt();
    }
  }

  for (int n = 0; n < MAX_CAM; n++) {
    for (int i = 0; i < 3; i++) {
      sShapeArith[n][i].bEn =
          settings.value(QString("shape_%1_%2_enable").arg(n).arg(i), true)
              .toBool();
      sShapeArith[n][i].nMin =
          settings.value(QString("shape_%1_%2_nMin").arg(n).arg(i), 1).toInt();
      sShapeArith[n][i].nMax =
          settings.value(QString("shape_%1_%2_nMax").arg(n).arg(i), 1000)
              .toInt();
    }
  }

  for (int i = 0; i < ARITH_MAX; i++) {
    bArithAnd[i] =
        settings.value(QString("arith_and_%1").arg(i), false).toBool();
    bSaveEn[i] =
        settings.value(QString("save_enable_%1").arg(i), true).toBool();
  }

  nRowCap = settings.value("img_row", 160).toInt();
  nRowRsv = settings.value("img_row_rsv", 32).toInt();
  nBorderVal = settings.value("border_value", 2).toInt();
  nSizeVal = settings.value("size_value", 5).toInt();
  nResizeLimit = settings.value("ratio_threshold", 0).toInt();
  fRatioVal = readFloat("ratio_value", 1.0f);
  nEdageCutVal = settings.value("edageCut_value", 1).toInt();
  resolution = settings.value("img_resolution", IMG_PIXEL).toInt();
  pixelDepth = settings.value("pixelDepth", 3).toInt();
  rowsPerUdpPkt = settings.value("rowsPerUdpPkt", 4).toInt();

  machine = settings.value("machine", SOC_MACHINE_K3).toInt();
  fAndCons = readFloat("and_cons", 0.4f);
  bRectMirror = settings.value("rect_mirror", true).toBool();
  nBGType = (uchar)settings.value("nBGType", BG_COLOR_BLUE).toChar().toLatin1();
  nBGColorThreshold = settings.value("nBGColorThreshold", 70).toInt();
  nBGColorRatio = settings.value("nBGColorRatio", 102).toInt();

  nModelType = settings.value("nModelType", 0).toInt();
  nEffectMaterialPoint = settings.value("nEffectMaterialPoint", 1).toInt();
  nSaveBGCount = settings.value("nSaveBGCount", 0).toInt();

  fSeparateCoeff = readFloat("Separate_Coeff", 0.2f);
  nBdThreshold = settings.value("Bad_Thread", 20).toInt();
  for (int i = 0; i < ARITH_MAX; i++) {
    bDilateEn[i] =
        settings.value(QString("bDilateEn_%1").arg(i), false).toBool();
  }
  nDilateVal = settings.value("nDilateVal", 0).toInt();
  // nCombinedId = settings.value("nCombinedId", 4).toInt();
  nShapeUsePre = settings.value("ShapeCross", 1).toInt();
  nShapeCutRow = settings.value("ShapeCut", 50).toInt();

  sorterOn = false;
#ifdef RS_SG
  nModelType = FGPlus_MODEL;
  resolution = 1024;
  nRowCap = 24;
  nRowRsv = 8;
#endif

  // 大米化验室算法参数
  strAlgRice.nSen[LIGHT_YELLOW] = readDouble("Sen_lightYellow", 47.0);
  strAlgRice.nSen[DARK_YELLOW] = readDouble("Sen_DarkYellow", 44.0);
  strAlgRice.nSen[SICKNESS] = readDouble("Sen_sickness", 140.0);
  strAlgRice.fOtherKindSen[0] = readDouble("fOtherKindSen0", 2.2);
  strAlgRice.fOtherKindSen[1] = readDouble("fOtherKindSen1", 2.7);
  strAlgRice.nBrokenSen = readDouble("nBrokenSen", 0.75);
  strAlgRice.nSen[BROKEN] = readDouble("Sen_Broken", 36.0);
  strAlgRice.nSen[SMALL_BROKEN] = readDouble("Sen_SmallBroken", 400.0);
  strAlgRice.fDarkSen[0] =
      readDouble("fDarkSen0", 150.0); // 暗米阈值1 150.0
  strAlgRice.fDarkSen[1] =
      readDouble("fDarkSen1", 51.0); // 暗米阈值2 51.0
  strAlgRice.isBoolQYS = settings.value("isBoolQYS", false).toBool();
  strAlgRice.bErrorNotWhite = settings.value("ErrorNotWhite", true).toBool();
  strAlgRice.holeWhiteGrade = readDouble("holeWhiteGrade", 0.5);

  // 糙米、稻谷、红米化验室算法参数
  strAlgBrown.fWhiteThr = readDouble("fWhiteThr", 90.0);
  strAlgBrown.fWhiteRate = readDouble("fWhiteRate", 0.3);

  if (settings.status() != QSettings::NoError) {
    qDebug("[ERR]: Failed to init, %d!", settings.status());
  }

  /** 共享参数 */
  resetShare();
}

/*!
 * \brief 保存
 */
void MyParams::save()
{
  //! 规避 Android libQt5Core.so.5.9.7 中 QSettings 序列化 float/double 时
  //! 触发 qnumeric_std_wrapper::__builtin_isinf(double) 无限递归栈溢出的 Bug
  auto formatDouble = [](double val) -> QString {
    char buf[64] = {0};
    snprintf(buf, sizeof(buf), "%.12g", val);
    return QString::fromLatin1(buf);
  };

  /** 全局参数 */
  QSettings settings(CNF_FILE, QSettings::IniFormat);
  settings.setValue("cam_num", nCamNum);
  for (int i = 0; i < MAX_CAM; i++) {
    settings.setValue(QString("cam_pxbegin_%1").arg(i), sCam[i].nPxBegin);
    settings.setValue(QString("cam_pxend_%1").arg(i), sCam[i].nPxEnd);
    settings.setValue(QString("cam_ejbegin_%1").arg(i), sCam[i].nEjBegin);
    settings.setValue(QString("cam_ejend_%1").arg(i), sCam[i].nEjEnd);
  }
  for (int n = 0; n < MAX_CAM; n++) {
    for (int i = 0; i < ARITH_MAX; i++) {
      settings.setValue(QString("arith_%1_%2_enable").arg(n).arg(i),
                        sArith[n][i].bEn);
      settings.setValue(QString("arith_%1_%2_cons").arg(n).arg(i),
                        formatDouble(sArith[n][i].fCons));
      settings.setValue(QString("arith_%1_%2_resize_ratio_width").arg(n).arg(i),
                        formatDouble(sArith[n][i].fResizeRatioW));
      settings.setValue(
          QString("arith_%1_%2_resize_ratio_height").arg(n).arg(i),
          formatDouble(sArith[n][i].fResizeRatioH));
      settings.setValue(QString("arith_%1_%2_fpga_bit").arg(n).arg(i),
                        sArith[n][i].nFpgaDataBit);
      settings.setValue(QString("arith_%1_%2_priority").arg(n).arg(i),
                        sArith[n][i].nPriority);
    }
  }

  for (int n = 0; n < MAX_CAM; n++) {
    for (int i = 0; i < 3; i++) {
      settings.setValue(QString("shape_%1_%2_enable").arg(n).arg(i),
                        sShapeArith[n][i].bEn);
      settings.setValue(QString("shape_%1_%2_nMin").arg(n).arg(i),
                        sShapeArith[n][i].nMin);
      settings.setValue(QString("shape_%1_%2_nMax").arg(n).arg(i),
                        sShapeArith[n][i].nMax);
    }
  }

  for (int i = 0; i < ARITH_MAX; i++) {
    settings.setValue(QString("save_enable_%1").arg(i), bSaveEn[i]);
    settings.setValue(QString("arith_and_%1").arg(i), bArithAnd[i]);
  }

  settings.setValue("img_row", nRowCap);
  settings.setValue("img_row_rsv", nRowRsv);
  settings.setValue("border_value", nBorderVal);
  settings.setValue("size_value", nSizeVal);
  settings.setValue("ratio_threshold", nResizeLimit);
  settings.setValue("ratio_value", formatDouble(fRatioVal));
  settings.setValue("edageCut_value", nEdageCutVal);
  settings.setValue("img_resolution", resolution);
  settings.setValue("pixelDepth", pixelDepth);
  settings.setValue("rowsPerUdpPkt", rowsPerUdpPkt);
  settings.setValue("currentModelId", struModeInfos.id);
  settings.setValue("machine", machine);
  settings.setValue("and_cons", formatDouble(fAndCons));
  settings.setValue("rect_mirror", bRectMirror);
  settings.setValue("nBGType", nBGType);
  settings.setValue("nBGColorThreshold", nBGColorThreshold);
  settings.setValue("nBGColorRatio", nBGColorRatio);

  settings.setValue("nModelType", nModelType);
  settings.setValue("nEffectMaterialPoint", nEffectMaterialPoint);
  settings.setValue("nSaveBGCount", nSaveBGCount);

  settings.setValue("Separate_Coeff", formatDouble(fSeparateCoeff));
  settings.setValue("Bad_Thread", nBdThreshold);

  for (int i = 0; i < ARITH_MAX; i++) {
    settings.setValue(QString("bDilateEn_%1").arg(i), bDilateEn[i]);
  }
  settings.setValue("nDilateVal", nDilateVal);

  settings.setValue("ShapeCross", nShapeUsePre);
  settings.setValue("ShapeCut", nShapeCutRow);

  // 大米化验室算法参数
  settings.setValue("Sen_lightYellow",
                    formatDouble(strAlgRice.nSen[LIGHT_YELLOW]));
  settings.setValue("Sen_DarkYellow",
                    formatDouble(strAlgRice.nSen[DARK_YELLOW]));
  settings.setValue("fOtherKindSen0",
                    formatDouble(strAlgRice.fOtherKindSen[0]));
  settings.setValue("fOtherKindSen1",
                    formatDouble(strAlgRice.fOtherKindSen[1]));
  settings.setValue("nBrokenSen", formatDouble(strAlgRice.nBrokenSen));
  settings.setValue("Sen_Broken", formatDouble(strAlgRice.nSen[BROKEN]));
  settings.setValue("Sen_SmallBroken",
                    formatDouble(strAlgRice.nSen[SMALL_BROKEN]));
  settings.setValue("Sen_sickness", formatDouble(strAlgRice.nSen[SICKNESS]));
  settings.setValue("fDarkSen0",
                    formatDouble(strAlgRice.fDarkSen[0])); // 暗米阈值1 150.0
  settings.setValue("fDarkSen1",
                    formatDouble(strAlgRice.fDarkSen[1])); // 暗米阈值2 51.0
  settings.setValue("isBoolQYS", strAlgRice.isBoolQYS);
  settings.setValue("ErrorNotWhite", strAlgRice.bErrorNotWhite);
  settings.setValue("holeWhiteGrade", formatDouble(strAlgRice.holeWhiteGrade));

  // 糙米、稻谷、红米化验室算法参数
  settings.setValue("fWhiteThr", formatDouble(strAlgBrown.fWhiteThr));
  settings.setValue("fWhiteRate", formatDouble(strAlgBrown.fWhiteRate));

  if (settings.status() != QSettings::NoError) {
    qDebug("[ERR]: Failed to save, %d!", settings.status());
  }
}

/*!
 * \brief 重置共享参数
 */
void MyParams::resetShare()
{
  nImgWid = resolution;
  nImgHei = IMG_ROW;
  nImgSize = resolution * nImgHei * gParams.pixelDepth;
  nRowSize = resolution * gParams.pixelDepth;
  nPktRow = rowsPerUdpPkt;
  bGpuFree = true;
  bOpeFree = true;
  nFPGABadDataR = 1;

  if (resolution == 512) {
    timeThreshold = nRowCap * 0.26;
  } else if (resolution == 2048) {
    timeThreshold = gParams.nRowCap * 0.067;
    nFPGABadDataR = 2;
  } else {
    timeThreshold = nRowCap * 0.13;
  }
  nImgBadDataSize = resolution / nFPGABadDataR * nImgHei / nFPGABadDataR;
}

/*!
 * \brief 遍历模型
 */
void MyParams::clearModels()
{
  for (int i = 0; i < MAX_MODEL; i++) {
    QString strPath;
    char path[MAX_NAME];
    char cfg[MAX_NAME] = "NULL";
    char cnf[MAX_NAME] = "NULL";

    QString strModel = QString("%1").arg(CNF_DIR);
    strcpy(path, strModel.toLatin1().data());
    memcpy(gParams.struModeInfos.modes[i].path, path, sizeof(path));
    memcpy(gParams.struModeInfos.modes[i].cfg, cfg, sizeof(cfg));
    memcpy(gParams.struModeInfos.modes[i].cnf, cnf, sizeof(cnf));
  }
  sModelLabels.clear();
  sModelType.clear();
  return;
}

/*!
 * \brief 遍历模型
 */
void MyParams::lookupModels(int modelIndex)
{
  clearModels();

  QStringList pathList;
  pathList << QString("%1Model%2").arg(CNF_DIR).arg(modelIndex);
  foreach (QString strPath, pathList) {
    QDir dir;
    if (!QDir(strPath).exists()) {
      qDebug("path:%s not exist", strPath.toLocal8Bit().data());
      continue;
    }

    dir.setPath(strPath);
    QStringList filters;
#ifdef NVIDIA
    filters << "*.cnf";
#elif defined BITMAIN
    filters << "*.bmodel";
#elif defined QUECTEL
    filters << "*.dlc" << "*.mydlc" << "*.mzw_lr1";
#elif defined ROCKCHIP
    filters << "*.rmodel";
#endif
    QStringList files = dir.entryList(filters);

    if (files.size() == 0)
      continue;

    for (int j = 0; j < files.size(); j++) {
      int index = -1;
      QString curFile = files.at(j);
      if (curFile.contains("HYSBro")) { // 大米-分类模型对碎米和整米等进行分类
        index = MODEL_FL;
      } else if (
          curFile.contains(
              "HYSSeg")) { // 大米-分割模型对病斑、背线、留胚和白米进行分类
        index = MODEL_FG;
      } else if (
          curFile.contains(
              "ZGM")) { // 蒸谷米-检测模型对背线、黑斑、黑粒、红粒、损伤和透色米进行分类
        index = MODEL_ZGM;
      } else if (curFile.contains("Brown")) { // 糙米、红米、稻谷
        index = MODEL_BROWN;
      } else if (curFile.contains("Paddy")) { // 稻谷品种识别
        index = MODEL_DG;
      } else if (curFile.contains("Variety")) {
        index = MODEL_DG_VARIETY;
      } else if (curFile.contains("MillBro")) { // 碾米段-糙米-分类模型
        index = MODEL_MILL;
      } else if (curFile.contains("MillSeg")) { // 碾米段-糙米-分割模型
        index = MODEL_MILL_FG;
      } else if (curFile.contains("mFV_A2-Dark")) { // 暗米识别
        index = MODEL_DARK;
      } else if (curFile.contains("HYSWhiteSeg")) { // 大米-边白
        index = MODEL_EDGEWHITE;
      } else if (curFile.contains("Lesion")) { // 大米物料下，塑料粒子模型
        index = MODEL_LESION;
      } else if (curFile.contains("crop", Qt::CaseInsensitive)) {
        index = MoDEL_CROP;
      }

      if (index != -1) {
        memcpy(gParams.struModeInfos.modes[index].cfg,
               curFile.toLocal8Bit().data(),
               strlen(curFile.toLocal8Bit().data()));

        qDebug("path[%d]: %s", index, gParams.struModeInfos.modes[index].path);
        qDebug("cfg[%d]: %s", index, gParams.struModeInfos.modes[index].cfg);
        qDebug("cnf[%d]: %s", index, gParams.struModeInfos.modes[index].cnf);
      }
    }

    filters.clear();
    filters << "*.txt";
    files = dir.entryList(filters);
    for (int j = 0; j < files.size(); j++) {
      int index = -1;
      QString curFile = files.at(j);
      if (curFile.contains("Bro")) {
        index = MODEL_FL;
        memcpy(gParams.struModeInfos.modes[index].cnf,
               curFile.toLocal8Bit().data(),
               strlen(curFile.toLocal8Bit().data()));
        index = MODEL_BROWN;
        memcpy(gParams.struModeInfos.modes[index].cnf,
               curFile.toLocal8Bit().data(),
               strlen(curFile.toLocal8Bit().data()));
        index = MODEL_DG_VARIETY;
        memcpy(gParams.struModeInfos.modes[index].cnf,
               curFile.toLocal8Bit().data(),
               strlen(curFile.toLocal8Bit().data()));
      } else if (curFile.contains("Seg")) {
        index = MODEL_FG;
        memcpy(gParams.struModeInfos.modes[index].cnf,
               curFile.toLocal8Bit().data(),
               strlen(curFile.toLocal8Bit().data()));
        index = MODEL_MILL_FG;
        memcpy(gParams.struModeInfos.modes[index].cnf,
               curFile.toLocal8Bit().data(),
               strlen(curFile.toLocal8Bit().data()));
      } else if (curFile.contains("ZGM")) {
        index = MODEL_MILL;
        memcpy(gParams.struModeInfos.modes[index].cnf,
               curFile.toLocal8Bit().data(),
               strlen(curFile.toLocal8Bit().data()));
        index = MODEL_DG;
        memcpy(gParams.struModeInfos.modes[index].cnf,
               curFile.toLocal8Bit().data(),
               strlen(curFile.toLocal8Bit().data()));
        index = MODEL_ZGM;
        memcpy(gParams.struModeInfos.modes[index].cnf,
               curFile.toLocal8Bit().data(),
               strlen(curFile.toLocal8Bit().data()));
        index = MODEL_LESION;
        memcpy(gParams.struModeInfos.modes[index].cnf,
               curFile.toLocal8Bit().data(),
               strlen(curFile.toLocal8Bit().data()));
      } else if (curFile.contains("White")) {
        index = MODEL_EDGEWHITE;
        memcpy(gParams.struModeInfos.modes[index].cnf,
               curFile.toLocal8Bit().data(),
               strlen(curFile.toLocal8Bit().data()));
      } else if (curFile.contains("crop", Qt::CaseInsensitive)) {
        index = MoDEL_CROP;
        memcpy(gParams.struModeInfos.modes[index].cnf,
               curFile.toLocal8Bit().data(),
               strlen(curFile.toLocal8Bit().data()));
      }
    }

       //! 优先解析 config.json 读取模型标签和模型类别，不存在时再回退读取 labels 和 *.txt
    if (gFlow.loadModelMetaFromDir(strPath, sModelLabels, sModelType)) {
      qDebug("model meta loaded from %s: sModelType=%s, sModelLabels=%s",
             strPath.toLocal8Bit().constData(),
             sModelType.toLocal8Bit().constData(),
             sModelLabels.toLocal8Bit().constData());
    }
    
    break;
  }
}

/*!
 * \brief 获取RK板地址
 */
int MyParams::getAddr()
{
  QFile file(ADDR_FILE);
  if (file.exists()) {
    if (file.open(QIODevice::ReadOnly)) {
      int nAddr = file.readAll().toInt();
      file.close();
      return nAddr;
    }
  } else {
    saveAddr(0);
  }
  return 0;
}

/*!
 * \brief 保存RK板地址
 */
void MyParams::saveAddr(int nAddr)
{
  QFile file(ADDR_FILE);
  if (file.open(QIODevice::WriteOnly)) {
    QTextStream out(&file);
    out << nAddr;
    file.close();
  }
}
