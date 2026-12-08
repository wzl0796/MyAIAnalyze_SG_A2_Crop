#include "myanalysis.h"
#include "ai_rk/lib/decrypt/include/DecryptModel.h"

#include "myparams.h"
#include "sched.h"
#include <sys/syscall.h>
#include <unistd.h>

#define MY_APPVER "1.02"

/*!
 * \brief 命令解析类
 * \param parent
 */
MyAnalysis::MyAnalysis(QObject *parent) : QObject(parent)
{
  QStringList strLst = gFlow.getModelLabelInfo();
  gParams.nGoodLabelId = strLst.count();
}

/*!
 * \brief 槽：初始化socket
 */
void MyAnalysis::sltInitSocket()
{
#if 1
  cpu_set_t mask;
  CPU_ZERO(&mask);
  CPU_SET(0, &mask);
  pid_t tid = static_cast<pid_t>(syscall(SYS_gettid));
  int syscallres = sched_setaffinity(tid, sizeof(mask), &mask);
  if (syscallres) {
    printf("Failed to set affinity, cpu=0\n");
  }
#endif

#ifdef UDP_TRANSFER
  m_socket = new QUdpSocket;
  if (m_socket->bind(QHostAddress::AnyIPv4, PORT_CMD)) {
    connect(m_socket, SIGNAL(readyRead()), this, SLOT(sltReadData()));
  }
#endif
}

/*!
 * \brief 槽：读取UDP命令数据
 */
void MyAnalysis::sltReadData()
{
  QByteArray array;
  while (m_socket->hasPendingDatagrams()) {
    array.resize(m_socket->pendingDatagramSize());
    m_socket->readDatagram(array.data(), array.size());

    _handleCommand(array);
  }
}

void MyAnalysis::sltReciveCommand(uchar *data, int len)
{
  // printf(" sltReciveCommand len: %d\n", len);
  // fflush(0);
  QByteArray array((const char *)data, len);
  _handleCommand(array);
}

void MyAnalysis::_handleCommand(QByteArray array)
{
#if PRINT_CMD
  printf("R(%d): ", array.size());
  int nSize = (array.size() > PRINT_LEN) ? PRINT_LEN : array.size();
  for (int i = 0; i < nSize; i++) {
    printf("%02x ", (uchar)array[i]);
  }
  printf("\n");
  fflush(0);
#endif
  if (array.size() == PKT_CMD_LEN && (uchar)array[PKT_CMD_HEADER_1] == 0xA5 &&
      (uchar)array[PKT_CMD_HEADER_2] == 0x5A &&
      (uchar)array[PKT_CMD_MODULE_TYPE] == MODULE_SOC) {
    int nCmd = array[PKT_CMD_CODE_1] * 256 + array[PKT_CMD_CODE_2];
    m_nAddr = array[PKT_CMD_MODULE_ADDR];

    //! 记录板地址信息
    int cnf_addr_new = m_nAddr | ((array[PKT_CMD_MODULE_TYPE - 1] & 0xf0) << 3);
    int cnf_addr_old = gParams.getAddr();
    gParams.nBoardAddr = cnf_addr_new;
    if (cnf_addr_new != cnf_addr_old) {
      gParams.saveAddr(cnf_addr_new);
    }

    //! 过滤重复命令
    if (nCmd == m_nCmd && m_nSerialNum == (uchar)array[PKT_CMD_SERIAL_NUM]) {
      return;
    }
    m_nCmd = nCmd;
    m_nSerialNum = (uchar)array[PKT_CMD_SERIAL_NUM];

    //! 解析命令
    if (nCmd == CMD_VERSION) {
      _analysisVersion(array);
    } else if (nCmd == CMD_IMAGE /*CMD_ONOFF*/) {
      _analysisOnOff(array);
    } else if (nCmd == CMD_RICE_ARITH_PARAM) {
      _analysisRiceArithData(array);
    } else if (nCmd == CMD_RICE_ARITH_PARAM2) {
      _analysisRiceArithData2(array);
    } else if (nCmd == CMD_RICE_ARITH_PARAM3) {
      _analysisRiceArithData3(array);
    } else if (nCmd == CMD_BROWN_ARITH_PARAM) {
      _analysisBrownArithData(array);
    } else if (nCmd == CMD_PADDY_ARITH_PARAM) {
      _analysisPaddyArithData(array);
    } else if (nCmd == CMD_PADDY_ARITH_PARAM2) {
      _analysisPaddyArithData2(array);
    } else if (nCmd == CMD_DEMESTICPADDY_ARITH) {
      _analysisDemesticPaddyArithData(array);
    } else if (nCmd == CMD_DEMESTICPADDY_ARITH2) {
      _analysisDemesticPaddyArithData2(array);
    } else if (nCmd == CMD_PARBOIL_ARITH_PARAM) {
      _analysisParboilArithData(array);
    } else if (nCmd == CMD_ARITH_PARAMS) {
      _analysisArithParams(array);
    } else if (nCmd == CMD_ARITH_PARAMS3) {
      _analysisArithParamsLast(array);
    } else if (nCmd == CMD_ARITH_PARAMS2) {
      _analysisArithParams2(array);
    } else if (nCmd == CMD_ADV_PARAMS) {
      _analysisAdvParams(array);
    } else if (nCmd == CMD_ADV_PARAMS2) {
      _analysisAdvParams2(array);
    } else if (nCmd == CMD_CHANNEL_INFO) {
      _analysisChannel(array);
    } else if (nCmd == CMD_SYSTEM_TIME) {
      _analysisSystemTime(array);
    } else if (nCmd == CMD_MODEL_MODE) {
      _analysisModelMode(array);
    } else if (nCmd == CMD_MODEL_INFO) {
      _analysisModelInfo(array);
    } else if (nCmd == CMD_MODEL_DEL) {
      _analysisDelModel(array);
    } else if (nCmd == CMD_MODEL_LABELS) {
      _analysisModelLabels(array);
    } else if (nCmd == CMD_UPGRADE_APP) {
      if (gParams.machine != SOC_MACHINE_K2) {
        int index = array.at(PKT_CMD_DATA_2);
        gParams.upgradeFile = strLst.at(index);
      }
      emit sigExecOperate(OP_UPGRADE_APP);
    } else if (nCmd == CMD_UPGRADE_MODEL) {
      _analysisUpgradeModel(array);
    } else if (nCmd == CMD_EXPORT_IMG && (uchar)array[PKT_CMD_DATA_1] == 1) {
      _analysisExportImg(array);
    } else if (nCmd == CMD_EXPORT_LOG && (uchar)array[PKT_CMD_DATA_1] == 1) {
      _analysisExportLog();
    } else if (nCmd == CMD_STATE_QUERY && (uchar)array[PKT_CMD_DATA_1] == 1) {
      _analysisState();
    } else if (nCmd == CMD_CLEAR_DATA && (uchar)array[PKT_CMD_DATA_1] == 1) {
      _analysisClearData();
    } else if (nCmd == CMD_SHUTDOWN && (uchar)array[PKT_CMD_DATA_1] == 1) {
      _analysisShutdown();
    } else if (nCmd == CMD_LOOKUP_FILE) {
      _analysisLookupFile(array);
    } else if (nCmd == CMD_MACHINE) {
      _analysisMachine(array);
    } else if (nCmd == CMD_UPGRADE_TYPE) {
      _analysisUpgradeType(array);
    } else if (nCmd == CMD_UPGRADE_STATE_QUERY) {
      _analysisUpgradeStateQuery();
    } else if (nCmd == CMD_UPGRADE_FILE_INFO) {
      _analysisUpgradeFileInfo(array);
    } else if (nCmd == CMD_SET_IP) {
      _analysisSetIP(array);
    } else if (nCmd == CMD_LABEL_AND_OR) {
      _analysisLabelAndOr(array);
    } else if (nCmd == CMD_LABEL_AND_OR2) {
      _analysisLabelAndOr2(array);
    } else if (nCmd == CMD_BACKGROUND) {
      _analysisBackground(array);
    } else if (nCmd == CMD_UPLOAD_IMAGE) {
      _analysisUploadImage(array);
    } else if (nCmd == CMD_UPGRADE_TRANS) {
      int index = array[PKT_CMD_DATA_1] & 0xff;
      gParams.upgradeFile = strLst.at(index);
      emit sigExecOperate(OP_COPY_FILE);
    } else if (nCmd == CMD_TRANSFILE_PAGE) {
      _analysisTransFilePage();
    } else if (nCmd == CMD_UPGRADE_FGPA_FAC || nCmd == CMD_UPGRADE_FGPA_USER) {
      gFlow.msleep(500);
      gFlow.saveInfo(QString("APP exit"));
      exit(0);
    } else if (nCmd == CMD_LABEL_RESIZE_RATIO) {
      _analysisLabelResizeRatio(array);
    } else if (nCmd == CMD_LABEL_RESIZE_RATIO2) {
      _analysisLabelResizeRatio2(array);
    } else if (nCmd == CMD_LABEL_FGPA) {
      _analysisLabelFPAG(array);
    } else if (nCmd == CMD_COMBINE_ARITH) {
      _analysisCombineFPAGArith(array);
    } else if (nCmd == CMD_SHAPE_PARAMS) {
      _analysisShapeParams(array);
    } else if (nCmd == CMD_STATISTIC_QUERY) {
      _analysisStatisticQuery(array);
    } else if (nCmd == CMD_WIPE) {
      _analysisWipe(array);
    } else if (nCmd == CMD_LABEL_IMG_SAVE_EN) {
      _analysisLabelImgSaveEn(array);
    } else if (nCmd == CMD_SIM_STATE) {
      _analysisSimState(array);
    }

    if (m_nOnOff == OFF) {
      if (nCmd == CMD_ARITH_PARAMS || nCmd == CMD_ARITH_PARAMS2 ||
          nCmd == CMD_ARITH_PARAMS3 || nCmd == CMD_ADV_PARAMS ||
          nCmd == CMD_ADV_PARAMS2 || nCmd == CMD_CHANNEL_INFO ||
          nCmd == CMD_MACHINE || nCmd == CMD_LABEL_AND_OR ||
          nCmd == CMD_LABEL_AND_OR2 || nCmd == CMD_BACKGROUND ||
          nCmd == CMD_LABEL_RESIZE_RATIO || nCmd == CMD_LABEL_RESIZE_RATIO2 ||
          nCmd == CMD_LABEL_FGPA || nCmd == CMD_COMBINE_ARITH ||
          nCmd == CMD_MODEL_MODE) {
        gParams.save();
      }
    }
  } else if ((uchar)array[PKT_UPGRADE_HEADER_1] == 0xF0 &&
             (uchar)array[PKT_UPGRADE_HEADER_2] == 0xA5 &&
             (uchar)array[PKT_UPGRADE_MODULE_TYPE] == MODULE_SOC) {
    _analysisUpgradeData(array);
  }
}

void MyAnalysis::sltLookupOk()
{
  QFile file(QString("%1/filelist").arg(CNF_DIR));
  if (!file.open(QIODevice::ReadOnly)) {
    printf("fail to read filelist!\n");
    fflush(0);
    return;
  }

  QTextStream in(&file);
  QString str = in.readAll().trimmed();
  strLst.clear();
  strLst = str.split(" ");

  QByteArray data;
  if (gParams.machine == SOC_MACHINE_K2) {
    data.resize(8);
    data[0] = 0;
    if (strLst.size() > 0) {
      QString strName = strLst.at(0);
      if (strName.contains("\n")) {
        strName.replace("\n", "");
      }
      gParams.upgradeFile = strName;
      data[0] = 1;
    }
  } else {
    data.resize(MAX_MODEL * MAX_NAME);
    memset(data.data(), 0, MAX_MODEL * MAX_NAME);

    char *pData = data.data();
    for (int i = 0; i < MAX_MODEL && i < strLst.count(); i++) {
      int len = strlen(strLst.at(i).toLocal8Bit().data());
      if (len > MAX_NAME) {
        len = MAX_NAME;
      }
      memcpy(pData + i * MAX_NAME, strLst.at(i).toLocal8Bit().data(), len);
    }
  }
  file.close();
  _writeData(CMD_LOOKUP_FILE, data);
}

/*!
 * \brief 解析开关供料
 * \param array
 */
void MyAnalysis::_analysisOnOff(QByteArray array)
{
  //! 开始检测，推理计数置0
  if ((uchar)array[PKT_CMD_DATA_1] == ON) {
    gParams.nMatType = (uchar)array[PKT_CMD_DATA_2];
    gParams.nSceneType = (uchar)array[PKT_CMD_DATA_3];
    gParams.nScene = (uchar)array[PKT_CMD_DATA_6];

    struArithRice *pStrAlgRice = &(gParams.strAlgRice);
    pStrAlgRice->isBoolQYS = (SCENE_SAMPLE == gParams.nScene) ? true : false;
    pStrAlgRice->isBoolZGM = (MATERIAL_STEAM_RICE == gParams.nMatType ||
                              MATERIAL_THAI_PARBOILED_RICE == gParams.nMatType);
    pStrAlgRice->isLesion = (0x01 == (uchar)array[PKT_CMD_DATA_7]);

    emit sigClearUDPData();
    if ((uchar)array[PKT_CMD_DATA_4] == ON) {
      gParams.bBigPic = (ON == (uchar)array[PKT_CMD_DATA_5]);
      emit sigSetThreadRunStatus(true);
    } else
      emit sigSetThreadRunStatus(false);

  } else if ((uchar)array[PKT_CMD_DATA_1] == OFF) {
    //        emit sigSetThreadRunStatus(false);
  }
}

/*!
 * \brief 解析算法参数(first 15)
 * \param array：命令包
 */
void MyAnalysis::_analysisArithParams(QByteArray array)
{
  int camId = (uchar)array[39];
  for (int i = ARITH_MIN; i < ARITH_SPLIT; i++) {
    gParams.sArith[camId][i].bEn =
        (uchar)array[PKT_CMD_DATA_1 + i * 2] > 0 ? true : false;
    gParams.sArith[camId][i].fCons =
        (float)array[PKT_CMD_DATA_2 + i * 2] / 100.0;
  }
  emit sigResetThreshold();
}

/*!
 * \brief 解析算法参数(last 15)
 * \param array
 */
void MyAnalysis::_analysisArithParamsLast(QByteArray array)
{
  int camId = (uchar)array[39];
  for (int i = ARITH_SPLIT; i < ARITH_MAX; i++) {
    int nBias = i - ARITH_SPLIT;
    gParams.sArith[camId][i].bEn =
        (uchar)array[PKT_CMD_DATA_1 + nBias * 2] > 0 ? true : false;
    gParams.sArith[camId][i].fCons =
        (float)array[PKT_CMD_DATA_2 + nBias * 2] / 100.0;
  }
  emit sigResetThreshold();
}

void MyAnalysis::_analysisArithParams2(QByteArray array)
{
  gParams.fRatioVal = (float)array[PKT_CMD_DATA_1] / 100.0;
  gParams.nResizeLimit = (uchar)array[PKT_CMD_DATA_2];
  gParams.nEdageCutVal = (uchar)array[PKT_CMD_DATA_3];

  gParams.nBdThreshold =
      (uchar)array[PKT_CMD_DATA_7] * 256 + (uchar)array[PKT_CMD_DATA_8];
  gParams.fSeparateCoeff = (char)array[PKT_CMD_DATA_9] / 100.0;
  gParams.nDilateVal = (char)array[PKT_CMD_DATA_10];

  for (int nIndex = 0; nIndex < ARITH_MAX; nIndex++) {
    gParams.bDilateEn[nIndex] =
        ((uchar)array[PKT_CMD_DATA_14 - (nIndex / 8)] >> (nIndex % 8)) & 0x01;
  }
  emit sigResetThreshold();
}

/*!
 * \brief 解析高级参数
 * \param array
 */
void MyAnalysis::_analysisAdvParams(QByteArray array)
{
  int nCamNum = (int)array[PKT_CMD_DATA_1];
  if (nCamNum > 0) {
    gParams.nCamNum = (nCamNum < MAX_CAM) ? nCamNum : MAX_CAM;
  }
  gParams.nRowCap =
      (uchar)array[PKT_CMD_DATA_2] * 256 + (uchar)array[PKT_CMD_DATA_3];
  gParams.nRowRsv =
      (uchar)array[PKT_CMD_DATA_4] * 256 + (uchar)array[PKT_CMD_DATA_5];
  gParams.nSaveType = (uchar)array[PKT_CMD_DATA_6];
  gParams.nEffectMaterialPoint =
      (int)array[PKT_CMD_DATA_8] * 256 + array[PKT_CMD_DATA_9];
  gParams.nSaveBGCount = (int)array[PKT_CMD_DATA_10];

  if (gParams.nRowCap <= 0) {
    gParams.nRowCap = 1;
  }

  gParams.nFPGABadDataR = 1;
  if ((array[PKT_CMD_DATA_7] & 0xff) == 0) {
    gParams.resolution = 512;
    gParams.rowsPerUdpPkt = 32;
  } else if ((array[PKT_CMD_DATA_7] & 0xff) == 2) {
    gParams.resolution = 2048;
    gParams.rowsPerUdpPkt = USB_ROWS_PER_PACKAGE;
    gParams.nFPGABadDataR = 2;
  } else {
    gParams.resolution = 1024;
    gParams.rowsPerUdpPkt = 16;
  }

  gParams.rowsPerUdpPkt = USB_ROWS_PER_PACKAGE;

  gParams.resetShare();

  int nPackLen = gParams.resolution * gParams.nPktRow * gParams.pixelDepth;
  emit sigSetPackLen(nPackLen);
}

/*!
 * \brief 解析高级参数2
 * \param array
 */
void MyAnalysis::_analysisAdvParams2(QByteArray array)
{
  int nModelType = (uchar)array[PKT_CMD_DATA_2];
  if (gParams.nModelType != nModelType) {
    gParams.nModelType = nModelType;
  }
}

/*!
 * \brief 解析像元信息
 * \param array
 */
void MyAnalysis::_analysisChannel(QByteArray array)
{
  for (int i = 0; i < gParams.nCamNum; i++) {
    int nOffset = PKT_CMD_DATA_1 + i * 6;
    gParams.sCam[i].nPxBegin = array[nOffset] * 256 + array[nOffset + 1];
    gParams.sCam[i].nPxEnd = array[nOffset + 2] * 256 + array[nOffset + 3];
    gParams.sCam[i].nEjBegin = array[nOffset + 4];
    gParams.sCam[i].nEjEnd = array[nOffset + 5];
  }
  emit sigResetChannel();
}

/*!
 * \brief 解析版本
 * \param array：请求包
 */
void MyAnalysis::_analysisVersion(QByteArray array)
{
  QString ver;
  QStringList verLst;
  int major = 0;
  int minor = 0;

  QByteArray data = _getByteArray(16);
  data[0] = array[8]; //! 命令序号
  data[1] = MODULE_SOC;
#ifdef NVIDIA
  data[3] = 0x00;
  data[4] = 0x4E;
#elif defined BITMAIN // 80300014
  data[3] = 00;
  data[4] = 14;
#elif defined ROCKCHIP
  data[3] = 01;
  data[4] = 18;
#elif defined QUECTEL
  data[3] = 02;
  data[4] = 69;
  data[5] = 03;
#endif

#ifdef Q_OS_UNIX
  ver = QString("%1").arg(MY_APPVER);
  verLst = ver.split(".");
  major = verLst.at(0).toInt();
  if (verLst.size() > 1) {
    minor = verLst.at(1).toInt();
  }
  data[6] = major;
  data[7] = minor;

  // SVN号
  data[8] = (MY_SVN >> 24) & 0x000000ff;
  data[9] = (MY_SVN >> 16) & 0x000000ff;
  data[10] = (MY_SVN >> 8) & 0x000000ff;
  data[11] = (MY_SVN >> 0) & 0x000000ff;
#endif
  _writeData(CMD_VERSION, data);

  // printf("recv version query\n");
}

/*!
 * \brief 导出图片
 * \param array
 */
void MyAnalysis::_analysisExportImg(QByteArray array)
{
  uchar cType = (uchar)array[PKT_CMD_DATA_2];
  if (cType == 0) { //! U盘接盒子
    emit sigExecOperate(OP_EXPORT_IMG);
  } else if (cType == 1) { //! U盘接屏
    emit sigExecOperate(OP_EXPORT_IMG_REMOTE);
  }
}

/*!
 * \brief 导出日志
 */
void MyAnalysis::_analysisExportLog()
{
#ifdef ROCKCHIP
  _sendLog();
#elif defined QUECTEL
  _sendLog();
#else
  emit sigExecOperate(OP_EXPORT_LOG);
#endif
}

/*!
 * \brief 状态反馈
 */
void MyAnalysis::_analysisState(void)
{
  QByteArray data = _getByteArray(8);
  data[0] = gParams.nOpStat;
  data[1] = gParams.nExportStat;
  data[2] = gParams.nConvertPercent;

  //! 磁盘空间反馈
  data[3] = 0x01; //! 磁盘空间有效位
  int nMBytes = gFlow.getDiskSpace() / MBYTES;
  if (nMBytes < 65536) {
    data[4] = nMBytes / 256;
    data[5] = nMBytes % 256;
  } else {
    data[4] = 0xFF;
    data[5] = 0xFF;
  }

  data[6] = gParams.nEffectImageCount >> 8;
  data[7] = gParams.nEffectImageCount & 0x00ff;

  _writeData(CMD_STATE_QUERY, data);
}

/*!
 * \brief 关机
 */
void MyAnalysis::_analysisShutdown()
{
  QByteArray data = _getByteArray(8);
  data[0] = 1;
  _writeData(CMD_SHUTDOWN, data);

  //! 回包后执行关机指令
  QProcess process;
  process.start("shutdown -h now");
  process.waitForFinished();
}

/*!
 * \brief 解析系统时间
 * \param array：数据
 */
void MyAnalysis::_analysisSystemTime(QByteArray array)
{
  QProcess process;
  QString str = QString("date -s \"%1-%2-%3 %4:%5:%6\"")
                    .arg((uchar)array[PKT_CMD_DATA_1] + 1970)
                    .arg((uchar)array[PKT_CMD_DATA_2])
                    .arg((uchar)array[PKT_CMD_DATA_3])
                    .arg((uchar)array[PKT_CMD_DATA_4])
                    .arg((uchar)array[PKT_CMD_DATA_5])
                    .arg((uchar)array[PKT_CMD_DATA_6]);

#ifdef QUECTEL
  str = QString("date \"%1-%2-%3 %4:%5:%6\"")
            .arg((uchar)array[PKT_CMD_DATA_1] + 1970)
            .arg((uchar)array[PKT_CMD_DATA_2])
            .arg((uchar)array[PKT_CMD_DATA_3])
            .arg((uchar)array[PKT_CMD_DATA_4])
            .arg((uchar)array[PKT_CMD_DATA_5])
            .arg((uchar)array[PKT_CMD_DATA_6]);
#endif

  process.start(gFlow.getCmd(str));
  process.waitForFinished();
  process.start(gFlow.getCmd("hwclock -w"));
  process.waitForFinished();

  //! 创建图像目录
  gFlow.createLabelImgDir();

  //! 删除一周前的图片目录
  _deleteOldLabelImgDir();
}

void MyAnalysis::_analysisModelMode(QByteArray array)
{
  short index = array[PKT_CMD_DATA_1] & 0xff;
  gParams.struModeInfos.id = index;
  emit sigModelMode(index);
  printf("%s %d:   index=%d   gParams.struModeInfos.id=%d\n", __FUNCTION__,
         __LINE__, index, gParams.struModeInfos.id);
  fflush(0);
}

void MyAnalysis::_analysisModelInfo(QByteArray array)
{
  int index = array[PKT_CMD_DATA_1];
  gParams.lookupModels(index);

  QByteArray data;
  ModelInfo tmpInfo;
  char cnf[MAX_NAME] = "NULL";
  for (int i = 0; i < MAX_MODEL; i++) {
    memcpy(tmpInfo.modes[i].path, QString("%1").arg(CNF_DIR).toLatin1().data(),
           MAX_NAME);
    memcpy(tmpInfo.modes[i].cfg, cnf, sizeof(cnf));
    memcpy(tmpInfo.modes[i].cnf, gParams.struModeInfos.modes[i].cfg, MAX_NAME);
    printf("cnf[%d]: %s\n", i, tmpInfo.modes[i].cnf);
    fflush(0);
  }
  data.resize(sizeof(tmpInfo));
  printf("size:%d\n", sizeof(tmpInfo));
  fflush(0);
  memcpy(data.data(), (char *)&tmpInfo, sizeof(tmpInfo));

  _writeData(CMD_MODEL_INFO, data);
}

void MyAnalysis::_analysisDelModel(QByteArray array)
{
  short index = array[PKT_CMD_DATA_1] & 0xff;
  emit sigDelModel(index);
}

void MyAnalysis::_analysisModelLabels(QByteArray array)
{
  int index = array[PKT_CMD_DATA_1];

  QStringList pathList;
  pathList << QString("%1").arg(CNF_DIR)
           << QString("%1Model%2/").arg(CNF_DIR).arg(index);

#ifdef PRODUCT_CROP
  foreach (QString strPath, pathList) {
    QString fileName = QString("%1config.json").arg(strPath);
    QFile file(fileName);
    if (!file.exists()) {
      continue;
    }
    if (!file.open(QIODevice::ReadOnly)) {
      printf("fail to open config.json: %s\n",
             fileName.toLocal8Bit().constData());
      fflush(0);
      return;
    }

    QByteArray data = file.readAll();
    file.close();

    //! 兼容 meyer 加密格式的 config.json（与 MyUtils::read_encrypted_file 一致）
    if (data.size() >= 10 && data.startsWith("meyer") && data.endsWith("meyer")) {
      QByteArray decrypted;
      const int contentLen = data.size() - 10;
      decrypted.resize(contentLen);
      static const unsigned char arr_key[6] = {0xA2, 0xB2, 0x12, 0x24, 0x33, 0x66};
      for (int i = 0; i < contentLen; ++i) {
        unsigned char ch = static_cast<unsigned char>(data.at(i + 5));
        for (int j = 0; j < 6; ++j) {
          ch ^= arr_key[j];
        }
        decrypted[i] = static_cast<char>(ch);
      }
      data = decrypted;
    }

    try {
      json config = json::parse(data.constData(), data.constData() + data.size());
      if (!config.is_object() || !config.contains("labels") ||
          !config["labels"].is_object()) {
        printf("invalid labels in config.json: %s\n",
               fileName.toLocal8Bit().constData());
        fflush(0);
        return;
      }

      QMap<int, QString> orderedLabels;
      const json &labelObject = config["labels"];
      for (json::const_iterator it = labelObject.begin();
           it != labelObject.end(); ++it) {
        bool indexOk = false;
        int labelIndex = QString::fromStdString(it.key()).toInt(&indexOk);
        if (!indexOk || labelIndex < 0 || !it.value().is_object() ||
            !it.value().contains("chs") || !it.value()["chs"].is_string() ||
            !it.value().contains("eng") || !it.value()["eng"].is_string() ||
            orderedLabels.contains(labelIndex)) {
          printf("invalid label entry in config.json: %s\n",
                 fileName.toLocal8Bit().constData());
          fflush(0);
          return;
        }
        orderedLabels.insert(
            labelIndex,
            QString::fromStdString(it.value()["chs"].get<std::string>()) + "/" +
                QString::fromStdString(it.value()["eng"].get<std::string>()));
      }

      QStringList labels;
      for (QMap<int, QString>::const_iterator it = orderedLabels.begin();
           it != orderedLabels.end(); ++it) {
        labels.append(it.value());
      }
      _writeData(CMD_MODEL_LABELS, labels.join(" ").toLocal8Bit());
      return;
    } catch (const json::exception &e) {
      printf("fail to parse config.json: %s\n", e.what());
      fflush(0);
      return;
    }
  }

  foreach (QString strPath, pathList) {
    QString fileName = QString("%1labels").arg(strPath);
    QFile file(fileName);
    if (!file.exists() || !file.open(QIODevice::ReadOnly)) {
      printf("fail to read labels!\n");
      fflush(0);
      continue;
    }

    QTextStream in(&file);
    QString str = in.readAll().trimmed();
    file.close();
    _writeData(CMD_MODEL_LABELS, str.toLocal8Bit());
    return;
  }
#else
  foreach (QString strPath, pathList) {
    QString fileName;
    fileName = QString("%1labels").arg(strPath);

    QFile file(fileName);
    if (!file.exists() || !file.open(QIODevice::ReadOnly)) {
      printf("fail to read labels!\n");
      fflush(0);
      continue;
    }

    QTextStream in(&file);
    QString str = in.readAll().trimmed();

    file.close();
    _writeData(CMD_MODEL_LABELS, str.toLocal8Bit());
    return;
  }
#endif
  //    QByteArray data;
  //    data.resize(ARITH_MAX*MAX_NAME_2+4);
  //    memset(data.data(), 0, ARITH_MAX*MAX_NAME_2+4);

  //    char* pData = data.data();

  //    printf("name count:%d\n",strLst.count());
  //    fflush(0);
  //    pData[0] = strLst.count()/256;
  //    pData[1] = strLst.count()%256;

  //    for (int i = 0; i < ARITH_MAX && i < strLst.count(); i++) {
  //        int len = strlen(strLst.at(i).toLocal8Bit().data());
  //        if (len > MAX_NAME_2) {
  //            len = MAX_NAME_2;
  //        }
  //        memcpy(pData+2+i*MAX_NAME_2, strLst.at(i).toLocal8Bit().data(),
  //        len);
  //    }
  //    file.close();
  //    _writeData(CMD_MODEL_LABELS, data);
}

void MyAnalysis::_analysisLookupFile(QByteArray array)
{
  int type = array[PKT_CMD_DATA_1] & 0xff;
  gParams.lookupType = QString::number(type);
  emit sigExecOperate(OP_LOOKUP_FILE);
}

void MyAnalysis::_analysisMachine(QByteArray array)
{
  gParams.machine = array[PKT_CMD_DATA_1] & 0xff;
}

/*!
 * \brief 清空数据
 */
void MyAnalysis::_analysisClearData()
{
  //    QProcess process;
  //    process.start(gFlow.getCmd(QString("rm -rf %1").arg(IMG_DIR)));
  //    process.waitForFinished();
  //    process.start(gFlow.getCmd(QString("rm -rf %1").arg(BACKUPS_DIR)));
  //    process.waitForFinished();
  //    process.start(gFlow.getCmd(QString("rm -f %1").arg(IMG_FILE)));
  //    process.waitForFinished();
  //    process.start(gFlow.getCmd(QString("mkdir -p %1").arg(IMG_DIR)));
  //    process.waitForFinished();
  //    system(QString("rm -f %1").arg(IMG_TMP_FILE).toLatin1().data());

  emit sigSetThreadRunStatus(false);
  for (int i = 0; i < MAX_CAM; ++i) {
    gParams.nImgRcv[i] = 0;
    gParams.nDisplayNum[i] = 0;
  }
  gParams.nImgNum = 0;
  gParams.nImgInter = 0;
  emit sigResetThreadQueue();
  emit sigClearUDPData();
  gSimRetMap.clear();

  QString sPath = QString("%1png/").arg(HOME);
  gFlow.clearImage(sPath);
  sPath = QString("%1png2/").arg(HOME);
  gFlow.clearImage(sPath);
}

/*!
 * \brief 设置IP
 * \param array
 */
void MyAnalysis::_analysisSetIP(QByteArray array)
{
#ifdef BITMAIN
  QString strIP = QString("%1.%2.%3.%4")
                      .arg((uchar)array[PKT_CMD_DATA_1])
                      .arg((uchar)array[PKT_CMD_DATA_2])
                      .arg((uchar)array[PKT_CMD_DATA_3])
                      .arg((uchar)array[PKT_CMD_DATA_4]);
  QProcess process;
  process.start(gFlow.getCmd(QString("ifconfig eth1 %1").arg(strIP)));
  process.waitForFinished();
#endif
}

/*!
 * \brief 升级类型
 * \param array
 */
void MyAnalysis::_analysisUpgradeType(QByteArray array)
{
  if (m_bFileComplete) {
    QProcess process;
    int nType = array[PKT_CMD_DATA_1];
    if (nType == UPGRADE_APP) {
      QString appTmpDir = "/data/local/tmp/app_tmp/";
      if (!QDir(appTmpDir).exists()) {
        process.start(gFlow.getCmd(QString("mkdir %1").arg(appTmpDir)));
        process.waitForFinished();
      }
      process.start(gFlow.getCmd(QString("umount %1").arg(appTmpDir)));
      process.waitForFinished();

      process.start(
          gFlow.getCmd(QString("mount %1 %2").arg(TMP_FILE).arg(appTmpDir)));
      if (process.waitForFinished()) {
        process.start(gFlow.getCmd(QString("mv %1MyAISorter2 %2MyAISorter2_bak")
                                       .arg(APP_DIR)
                                       .arg(APP_DIR)));
        process.waitForFinished();
        process.start(gFlow.getCmd(QString("sync")));
        process.waitForFinished();

        process.start(gFlow.getCmd(QString("cp %1MyAIAnalyze %2MyAISorter2")
                                       .arg(appTmpDir)
                                       .arg(APP_DIR)));
        if (process.waitForFinished()) {
          process.start(gFlow.getCmd(QString("sync")));
          process.waitForFinished();
          m_nUpgradeStat = UPGRADE_OK;
        } else {
          process.start(
              gFlow.getCmd(QString("mv %1MyAISorter2_bak %2MyAISorter2")
                               .arg(APP_DIR)
                               .arg(APP_DIR)));
          process.waitForFinished();
          process.start(gFlow.getCmd(QString("sync")));
          process.waitForFinished();

          m_nUpgradeStat = UPGRADE_FILE_REPLACE_FAILED;
          gFlow.saveInfo(
              QString("UPGRADE_APP stat UPGRADE_FILE_REPLACE_FAILED 0"));
        }

        process.start(gFlow.getCmd(QString("umount %1").arg(appTmpDir)));
        process.waitForFinished();
      } else {
        m_nUpgradeStat = UPGRADE_FILE_REPLACE_FAILED;
        gFlow.saveInfo(
            QString("UPGRADE_APP stat UPGRADE_FILE_REPLACE_FAILED 1"));
      }
    } else if (nType == UPGRADE_MODEL) {
      //! 模型索引
      short nIndex = array[PKT_CMD_DATA_2];

      printf("%s %d: UPGRADE_MODEL index:%d\n", __FUNCTION__, __LINE__, nIndex);
      fflush(0);

      QDir dir(QString("%1Model%2/").arg(CNF_DIR).arg(nIndex));
      if (!dir.exists()) {
        if (!QDir().mkpath(QString("%1Model%2/").arg(CNF_DIR).arg(nIndex))) {
          m_nUpgradeStat = UPGRADE_FILE_REPLACE_FAILED;
          return;
        }
      }

      process.start(
          gFlow.getCmd(QString("mv %1 %2").arg(TMP_FILE).arg(TMP_ZIP_FILE)));
      if (!process.waitForFinished() ||
          process.exitStatus() != QProcess::NormalExit ||
          process.exitCode() != 0) {
        m_nUpgradeStat = UPGRADE_FILE_REPLACE_FAILED;
        return;
      }

      //! 创建cnf/Tmp/目录
      const QString tmpPath = QString("%1Tmp/").arg(CNF_DIR);
      QDir tmpdir(tmpPath);
      if (tmpdir.exists() && !tmpdir.removeRecursively()) {
        m_nUpgradeStat = UPGRADE_FILE_REPLACE_FAILED;
        return;
      }
      if (!QDir().mkpath(tmpPath)) {
        m_nUpgradeStat = UPGRADE_FILE_REPLACE_FAILED;
        return;
      }

      //! 解压至cnf/Tmp/目录
      if (!gFlow._zipReader(TMP_ZIP_FILE, tmpPath)) {
        QDir(tmpPath).removeRecursively();
        m_nUpgradeStat = UPGRADE_FILE_REPLACE_FAILED;
        return;
      }

      process.start(gFlow.getCmd(QString("sync")));
      process.waitForFinished();

      //! 模型文件可能位于解压目录顶层，或唯一的一级子目录中
      QString modelSourcePath = tmpPath;
      QDir extractedDir(tmpPath);
      QFileInfoList modelFiles = extractedDir.entryInfoList(
          QStringList() << "*.dlc" << "*.mydlc", QDir::Files);
      if (modelFiles.isEmpty()) {
        QFileInfoList subDirs =
            extractedDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
        QStringList modelDirs;
        foreach (QFileInfo subDir, subDirs) {
          QDir candidateDir(subDir.absoluteFilePath());
          if (!candidateDir
                   .entryInfoList(QStringList() << "*.dlc" << "*.mydlc",
                                  QDir::Files)
                   .isEmpty()) {
            modelDirs << subDir.absoluteFilePath();
          }
        }
        if (modelDirs.size() != 1) {
          QDir(tmpPath).removeRecursively();
          m_nUpgradeStat = UPGRADE_FILE_REPLACE_FAILED;
          return;
        }
        modelSourcePath = modelDirs.first();
      }

      //! 1.
      //! 先清理目标目录：删除/data/cnf/下的文件(保留文件夹)，清空/data/cnf/Modelx/下的所有内容
      const QString modelPath = QString("%1Model%2/").arg(CNF_DIR).arg(nIndex);
      const QString cnfPath = QString("%1").arg(CNF_DIR);

      QDir sourceDir(modelSourcePath);
      QFileInfoList sourceFiles =
          sourceDir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);

      bool bUpgradeSuccess = !sourceFiles.isEmpty();
      if (bUpgradeSuccess) {
        //! /data/cnf 目录下的文件全部删除，文件夹保留
        QDir cnfDir(cnfPath);
        QFileInfoList oldFiles =
            cnfDir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
        foreach (QFileInfo oldFile, oldFiles) {
          const QString fileName = oldFile.fileName();
          if (fileName == "log.txt" || fileName.startsWith("cnf")) {
            continue;
          }
          if (!QFile::remove(oldFile.absoluteFilePath())) {
            bUpgradeSuccess = false;
            break;
          }
        }
      }

      QDir modelDir(modelPath);
      if (bUpgradeSuccess) {
        //! /data/cnf/Modelx 目录下的所有内容（文件及子目录）全部删除
        if (modelDir.exists() && !modelDir.removeRecursively()) {
          bUpgradeSuccess = false;
        } else if (!QDir().mkpath(modelPath)) {
          bUpgradeSuccess = false;
        }
      }

      if (bUpgradeSuccess) {
        //! 2. 仅将解压目录中的所有文件拷贝至 /data/cnf/Modelx/
        foreach (QFileInfo sourceFile, sourceFiles) {
          QString destination = modelDir.filePath(sourceFile.fileName());
          if (!QFile::copy(sourceFile.absoluteFilePath(), destination)) {
            bUpgradeSuccess = false;
            break;
          }
        }
      }

      if (bUpgradeSuccess) {
        process.start(gFlow.getCmd(QString("sync")));
        process.waitForFinished();
      }

      //! 删除cnf/Tmp/目录
      QDir(tmpPath).removeRecursively();

      m_nUpgradeStat =
          bUpgradeSuccess ? UPGRADE_OK : UPGRADE_FILE_REPLACE_FAILED;
    }
  } else {
    gFlow.saveInfo(QString("recv upgrade type, but file not complete"));
  }
}

bool MyAnalysis::removeOldModelAndCnf(QString sPath, QString sSourcePath)
{
  QDir dir;
  dir.setPath(sSourcePath);
  dir.setFilter(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);

  //! step1:模型文件
  QFileInfoList list = dir.entryInfoList(QStringList() << "*.dlc" << "*.mydlc");
  if (list.count() <= 0) {
    m_nUpgradeStat = UPGRADE_FILE_REPLACE_FAILED;
    return false;
  } else {
    QStringList keyWordList, searchList;
    searchList << "HYSBro" << "HYSSeg" << "ZGM" << "MillBro" << "MillSeg"
               << "Paddy" << "Brown" << "Variety" << "mFV_A2-Dark"
               << "HYSWhiteSeg";

    //! 寻找要替换的模型文件
    foreach (QFileInfo info, list) {
      foreach (QString search, searchList) {
        if (info.absoluteFilePath().contains(search)) {
          keyWordList << search;
          break;
        }
      }
    }

    if (keyWordList.isEmpty()) {
      m_nUpgradeStat = UPGRADE_FILE_REPLACE_FAILED;
      return false;
    }

    //! 遍历cnf目录下模型文件
    dir.setPath(sPath);
    dir.setFilter(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    QFileInfoList files =
        dir.entryInfoList(QStringList() << "*.dlc" << "*.mydlc");
    foreach (QString keyWord, keyWordList) {
      foreach (QFileInfo file, files) {
        if (file.absoluteFilePath().contains(keyWord)) {
          //! 删除同样关键字模型文件
          QString sCmd =
              gFlow.getCmd(QString("rm -f %1").arg(file.absoluteFilePath()));
          SystemCmd(sCmd.toLatin1().data());
        }
      }
    }
  }

  //! step2:配置文件(*.txt)
  dir.setPath(sSourcePath);
  dir.setFilter(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);

  list.clear();
  list = dir.entryInfoList(QStringList() << "*.txt");
  if (list.count() > 0) {
    QStringList keyWordList, searchList;
    searchList << "Bro" << "Seg" << "ZGM";

    //! 寻找要替换的配置文件
    foreach (QFileInfo info, list) {
      foreach (QString search, searchList) {
        if (info.absoluteFilePath().contains(search)) {
          keyWordList << search;
          break;
        }
      }
    }

    if (!keyWordList.isEmpty()) {
      //! 遍历cnf目录下配置文件
      dir.setPath(sPath);
      dir.setFilter(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
      QFileInfoList files = dir.entryInfoList(QStringList() << "*.txt");
      foreach (QString keyWord, keyWordList) {
        foreach (QFileInfo file, files) {
          if (file.absoluteFilePath().contains(keyWord)) {
            //! 删除同样关键字配置文件
            QString sCmd =
                gFlow.getCmd(QString("rm -f %1").arg(file.absoluteFilePath()));
            SystemCmd(sCmd.toLatin1().data());
          }
        }
      }
    }
  }

  //! step3:配置文件(config.json)
  if (QFile::exists(QDir(sSourcePath).filePath("config.json"))) {
    QString targetJson = QDir(sPath).filePath("config.json");
    if (QFile::exists(targetJson)) {
      QString sCmd = gFlow.getCmd(QString("rm -f %1").arg(targetJson));
      SystemCmd(sCmd.toLatin1().data());
    }
  }

  return true;
}

/*!
 * \brief 拷贝模型至cnf目录
 * \return
 */
bool MyAnalysis::_copyModelToCnfDir()
{
  QDir dir(CNF_DIR);
  QFileInfoList list =
      dir.entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot);
  QStringList strListDir;

  //! 查询cnf目录下模型文件
  foreach (QFileInfo info, list) {
    if (info.absoluteFilePath().contains("dlc") ||
        info.absoluteFilePath().contains("mydlc")) {
      return true;
    } else if (info.isDir()) {
      strListDir.push_back(info.absoluteFilePath());
    }
  }

  //! 查询cnf目录子文件夹下模型文件
  foreach (QString strDir, strListDir) {
    QDir dir(strDir);
    list = dir.entryInfoList(QStringList() << "*.dlc" << "*.mydlc");
    if (list.size() > 0) {
      //! 将当前目录下文件拷贝至上一级目录
      QString sCmd =
          gFlow.getCmd(QString("mv %1/* %2").arg(strDir).arg(CNF_DIR));
      SystemCmd(sCmd.toLatin1().data());
      //! 删除当前目录
      sCmd = gFlow.getCmd(QString("rm -rf %1").arg(strDir));
      SystemCmd(sCmd.toLatin1().data());
      return true;
    }
  }

  return false;
}

/*!
 * \brief 升级状态查询
 */
void MyAnalysis::_analysisUpgradeStateQuery()
{
  QByteArray data = _getByteArray(8);
  data[0] = m_nUpgradeStat;
  _writeData(CMD_UPGRADE_STATE_QUERY, data);
}

/*!
 * \brief 升级文件信息
 * \param array
 */
void MyAnalysis::_analysisUpgradeFileInfo(QByteArray array)
{
  _resetgUpgradeInfo();
  m_nFileCount =
      (uchar)array[PKT_CMD_DATA_1] * 256 + (uchar)array[PKT_CMD_DATA_2];
}

/*!
 * \brief 升级数据
 * \param array
 */
void MyAnalysis::_analysisUpgradeData(QByteArray array)
{
  int nIdx = (uchar)array[PKT_UPGRADE_INDEX_1] * 256 +
             (uchar)array[PKT_UPGRADE_INDEX_2];
  int nDataLen = (uchar)array[PKT_UPGRADE_DATA_LEN_1] * 256 +
                 (uchar)array[PKT_UPGRADE_DATA_LEN_2];
  if (nIdx < m_nFileCount - 1) {
    if (nIdx == m_nFileIndex) {
      if (nIdx == 0) {
        m_data.clear();
      }

      m_data.append(array.mid(PKT_UPGRADE_DATA_1, nDataLen));
      m_nFileIndex++;
    } else {
      m_nUpgradeStat = UPGRADE_FILE_LACK;
      gFlow.saveInfo(QString("upgrade stat UPGRADE_FILE_LACK 1"));
    }
  } else if (nIdx == m_nFileCount - 1) { //! MD5校验
    QByteArray md5Remote = array.mid(PKT_UPGRADE_DATA_1, nDataLen);
    QByteArray md5Local;

    QCryptographicHash md5(QCryptographicHash::Md5);
    md5.addData(m_data);
    md5Local = md5.result();
    if (md5Local == md5Remote) {
      QFile file(TMP_FILE);
      QFile::OpenMode mode(QIODevice::Truncate | QIODevice::WriteOnly);
      if (file.open(mode)) {
        file.write(m_data);
        file.close();
      } else {
        m_nUpgradeStat = UPGRADE_FILE_LACK;
        gFlow.saveInfo(QString("upgrade stat UPGRADE_FILE_LACK 0"));
      }

      m_bFileComplete = true;
    } else {
      m_nUpgradeStat = UPGRADE_FILE_VERTIFY_FAILED;
      gFlow.saveInfo(QString("upgrade stat UPGRADE_FILE_VERTIFY_FAILED"));
    }
  }
}

/*!
 * \brief 升级数据_USB
 * \param array
 */
void MyAnalysis::_analysisUpgradeData_USB(QByteArray array)
{
  int nIdx = ((uchar)(array[PKT_UPGRADE_INDEX_1] & 0x7f)) * 256 +
             (uchar)array[PKT_UPGRADE_INDEX_2];
  int nSubIdx = ((uchar)array[PKT_UPGRADE_INDEX_1]) >> 7;
  int nDataLen = (uchar)array[PKT_UPGRADE_DATA_LEN_1] * 256 +
                 (uchar)array[PKT_UPGRADE_DATA_LEN_2];
  int nValidLen = (30 * 1024);

  if (0 == nSubIdx) {
    if (nDataLen > nValidLen) {
      nDataLen = nValidLen;
    }
  } else if (1 == nSubIdx) {
    if (nDataLen < nValidLen) {
      nDataLen = 0;
    } else {
      nDataLen = nDataLen - nValidLen;
    }
  }

  if (nDataLen <= 0)
    return;

  if (nIdx < m_nFileCount - 1) {
    if (nIdx == m_nFileIndex) {
      QFile file(TMP_FILE);
      //! 序号为0时清空tmp文件
      QFile::OpenMode mode = (nIdx == 0 && nSubIdx == 0)
                                 ? (QIODevice::Truncate | QIODevice::WriteOnly)
                                 : (QIODevice::Append);
      if (file.open(mode)) {
        file.write(array.data() + PKT_UPGRADE_DATA_1, nDataLen);
        file.close();

        qDebug("----m_nFileIndex:%d, nIdx:%d, nSubIdx:%d, nDataLen:%d write ok",
               m_nFileIndex, nIdx, nSubIdx, nDataLen);

        if (1 == nSubIdx)
          m_nFileIndex++;
      } else {
        m_nUpgradeStat = UPGRADE_FILE_LACK;
      }
    } else {
      m_nUpgradeStat = UPGRADE_FILE_LACK;
    }
  } else if ((nIdx == m_nFileCount - 1) && nSubIdx == 0) { //! MD5校验
    QByteArray md5Remote = array.mid(PKT_UPGRADE_DATA_1, nDataLen);
    QByteArray md5Local;
    QCryptographicHash md5(QCryptographicHash::Md5);
    QFile file(TMP_FILE);
    if (file.open(QIODevice::ReadOnly)) {
      QByteArray data = file.readAll();
      file.close();

      md5.addData(data);
      md5Local = md5.result();
#ifdef DEBUG
      printf("md5Local: ");
      for (int i = 0; i < md5Local.length(); i++) {
        printf("%02x ", md5Local.at(i));
      }
      printf("\n");
      printf("md5Remote: ");
      for (int i = 0; i < md5Remote.length(); i++) {
        printf("%02x ", md5Remote.at(i));
      }
      printf("\n");
#endif

      if (md5Local == md5Remote) {
        m_bFileComplete = true;
        qDebug(" m_bFileComplete----");

      } else {
        m_nUpgradeStat = UPGRADE_FILE_VERTIFY_FAILED;
        qDebug(" m_bFileComplete---md5 failed-");
      }
    } else {
      m_nUpgradeStat = UPGRADE_FILE_LACK;
      qDebug(" m_bFileComplete---UPGRADE_FILE_LACK-");
    }
    gFlow.printInfo(QString("_analysisUpgradeData_USB: %1, %2, %3, %4")
                        .arg(__FILE__)
                        .arg(__FUNCTION__)
                        .arg(__LINE__)
                        .arg(m_nUpgradeStat));
  }
}

/*!
 * \brief 升级模型
 * \param array
 */
void MyAnalysis::_analysisUpgradeModel(QByteArray array)
{
  int nFileLocation = array[PKT_CMD_DATA_1] & 0xFF;
  gParams.upgradeModelId = array[PKT_CMD_DATA_2] & 0xFF;
  if (gParams.machine != SOC_MACHINE_K2) {
    int index = array[PKT_CMD_DATA_3] & 0xff;
    if (strLst.size() >= (index + 1)) {
      gParams.upgradeFile = strLst.at(index);
    }
  }

  if (nFileLocation == FILE_UDISK) {
    emit sigExecOperate(OP_UPGRADE_MODEL);
  } else if (nFileLocation == FILE_LOCAL) {
    emit sigExecOperate(OP_UPGRADE_MODEL_LOCAL);
  }
}

/*!
 * \brief 标签与或
 * \param array
 */
void MyAnalysis::_analysisLabelAndOr(QByteArray array)
{
  gParams.bRectMirror = ((uchar)array[PKT_CMD_DATA_1] == 1) ? true : false;
  gParams.fAndCons = (float)array[PKT_CMD_DATA_2] / 100.0;
  for (int i = 0; i < ARITH_SPLIT; i++) {
    gParams.bArithAnd[i] =
        ((uchar)array[PKT_CMD_DATA_3 + i] == 1) ? true : false;
  }
}

/*!
 * \brief 标签与或2
 * \param array
 */
void MyAnalysis::_analysisLabelAndOr2(QByteArray array)
{
  for (int i = ARITH_SPLIT; i < ARITH_MAX; i++) {
    int nBias = i - ARITH_SPLIT;
    gParams.bArithAnd[i] =
        ((uchar)array[PKT_CMD_DATA_3 + nBias] == 1) ? true : false;
  }
}

/*!
 * \brief 背景信息
 * \param array
 */
void MyAnalysis::_analysisBackground(QByteArray array)
{
  gParams.nBGType = (uchar)array[PKT_CMD_DATA_1];
  gParams.nBGColorThreshold =
      ((array[PKT_CMD_DATA_1 + 1] << 8) | (array[PKT_CMD_DATA_1 + 2]));
  gParams.nBGColorRatio = array[PKT_CMD_DATA_1 + 3];
  printf("_analysisBackground, nBGType: %d,  nBGColorThreshold: %d,  "
         "nBGColorRatio: %d   \n",
         gParams.nBGType, gParams.nBGColorThreshold, gParams.nBGColorRatio);
  fflush(0);
}

/*!
 * \brief 模型高度
 * \param array
 */
void MyAnalysis::_analysisModelHeight(QByteArray array)
{
  QByteArray data = _getByteArray(8);
  data[0] = (gParams.nModelHeight >> 8) & 0xff;
  data[1] = (gParams.nModelHeight & 0xff);
  data[2] = (gParams.nModelWidth >> 8) & 0xff;
  data[3] = (gParams.nModelWidth & 0xff);
  //_writeData(CMD_MODEL_HEIGHT, data);
}

/*!
 * \brief 图像上传
 */
void MyAnalysis::_analysisUploadImage(QByteArray array)
{
  QByteArray data;
#ifdef UDP_TRANSFER
  _sendUnusedPacket();
#endif

  static QByteArray baTotal;
  static int nTotal;
  static int nRemainder;
  QFile file(IMG_FILE);
  if ((int)array[PKT_CMD_DATA_1] == 0) { //!
    if (file.size() > GBYTES) { //! 定义最大支持导出文件大小
      data = _getByteArray(PKT_SIZE_UPLOAD_IMAGE);
      data[0] = 0xFF;
      data[1] = 0xFF;
      _writeData(CMD_UPLOAD_IMAGE, data);
    } else {
      if (file.open(QIODevice::ReadOnly)) {
        baTotal = file.readAll();
        file.close();
        nTotal = baTotal.size() / DATA_SIZE_UPLOAD_IMAGE;
        nRemainder = baTotal.size() % DATA_SIZE_UPLOAD_IMAGE;
        nTotal = (nRemainder > 0) ? (nTotal + 1) : nTotal;
        data = _getByteArray(PKT_SIZE_UPLOAD_IMAGE);
        data[0] = nTotal / 256;
        data[1] = nTotal % 256;
        _writeData(CMD_UPLOAD_IMAGE, data);
      } else {
        data = _getByteArray(PKT_SIZE_UPLOAD_IMAGE);
        _writeData(CMD_UPLOAD_IMAGE, data);
      }
    }
  } else {
    int index = array[PKT_CMD_DATA_1 + 1] * 256 + array[PKT_CMD_DATA_1 + 2];

    //! 发送有效数据包
    data[0] = nTotal / 256;
    data[1] = nTotal % 256;
    data[2] = index / 256;
    data[3] = index % 256;
    int nSize = DATA_SIZE_UPLOAD_IMAGE;
    if (nRemainder > 0 && index == nTotal - 1) {
      nSize = nRemainder;
    }
    data[4] = nSize / 256;
    data[5] = nSize % 256;

    QByteArray baData = baTotal.mid(DATA_SIZE_UPLOAD_IMAGE * index, nSize);
    QCryptographicHash md5(QCryptographicHash::Md5);
    md5.addData(baData);
    QByteArray baMD5 = md5.result();
    data.append(baMD5);  //! 添加MD5校验码
    data.append(baData); //! 添加文件数据
    data.resize(PKT_SIZE_UPLOAD_IMAGE);
    _writeData(CMD_UPLOAD_IMAGE, data);
    data.clear();
    if (index == nTotal - 1) {
      baTotal.clear();
      nTotal = 0;
      nRemainder = 0;
    }
  }
}

void MyAnalysis::_analysisTransFilePage()
{
  gParams.nOpStat = 3;
  QFile file("/home/linaro/meyer.rpd");
  int rpdSize = file.size();
  int pageCount = FILE_SIZE_4M / 256;
  if (rpdSize >= FILE_SIZE_8M) {
    pageCount = FILE_SIZE_8M / 256;
  } else if (rpdSize >= FILE_SIZE_4M) {
    pageCount = FILE_SIZE_4M / 256;
  } else if (rpdSize >= FILE_SIZE_2M) {
    pageCount = FILE_SIZE_2M / 256;
  } else if (rpdSize >= FILE_SIZE_1M) {
    pageCount = FILE_SIZE_1M / 256;
  } else if (rpdSize >= FILE_SIZE_512K) {
    pageCount = FILE_SIZE_512K / 256;
  } else if (rpdSize >= FILE_SIZE_256K) {
    pageCount = FILE_SIZE_256K / 256;
  }
  pageCount -= 1;
  QByteArray data;
  data.resize(8);
  data.fill(0);
  data[0] = pageCount >> 8;
  data[1] = pageCount & 0xff;

  // 下发1005给转接板
  QByteArray pkt =
      gFlow.packetData(MODULE_TRANSFER_BOARD, 0, CMD_TRANSFILE_PAGE, data);
  m_socket->writeDatagram(pkt, QHostAddress(IP_DST), PORT_CMD);

  // 下发1006给转接板
  if (file.open(QFile::ReadOnly)) {
    QByteArray fileData = file.readAll();
    pageCount = file.size() / 1024;
    file.close();
    qDebug() << QString("rpd.page: %1; file.size: %2")
                    .arg(pageCount)
                    .arg(file.size());
    for (int i = 0; i < pageCount; i++) {
      pkt = gFlow.packetUpgradeData(MODULE_TRANSFER_BOARD, 0, CMD_TRANSFILE, i,
                                    fileData.mid(i * 1024, 1024));
      m_socket->writeDatagram(pkt, QHostAddress(IP_DST), PORT_CMD);
      gFlow.msleep(1);
    }

    gParams.nOpStat = 1;
  } else {
    gParams.nOpStat = 2;
  }

  gParams.nOpStat = 1;
}

/*!
 * \brief 标签框缩放比例
 * \param array
 */
void MyAnalysis::_analysisLabelResizeRatio(QByteArray array)
{
  for (int i = 0; i < ARITH_SPLIT; i++) {
    gParams.sArith[CAM_1][i].fResizeRatioW =
        (uchar)array[i * 2 + PKT_CMD_DATA_1] / 100.0;
    gParams.sArith[CAM_1][i].fResizeRatioH =
        (uchar)array[i * 2 + PKT_CMD_DATA_1 + 1] / 100.0;
  }
}

void MyAnalysis::_analysisLabelResizeRatio2(QByteArray array)
{
  for (int i = ARITH_SPLIT; i < ARITH_MAX; i++) {
    int nBias = i - ARITH_SPLIT;
    gParams.sArith[CAM_1][i].fResizeRatioW =
        (uchar)array[nBias * 2 + PKT_CMD_DATA_1] / 100.0;
    gParams.sArith[CAM_1][i].fResizeRatioH =
        (uchar)array[nBias * 2 + PKT_CMD_DATA_1 + 1] / 100.0;
  }
}

void MyAnalysis::_analysisLabelFPAG(QByteArray array)
{
  for (int i = 0; i < ARITH_MAX; i++) {
    gParams.sArith[CAM_1][i].nFpgaDataBit = -1;
  }

  for (int n = PKT_CMD_DATA_1; n < PKT_CMD_DATA_10; n++) {
    uchar nLabelId = (uchar)array[n];
    if (nLabelId < ARITH_MAX && nLabelId > 0) {
      gParams.sArith[CAM_1][nLabelId].nFpgaDataBit = (n - PKT_CMD_DATA_1);
    }
  }
  emit sigResetThreshold();
}

void MyAnalysis::_analysisCombineFPAGArith(QByteArray array)
{
  for (int n = PKT_CMD_DATA_1; n < PKT_CMD_DATA_10; n++) {
    uchar nLabelId = (uchar)array[n];
    if (nLabelId == 1) {
      gParams.bFPGAEn = true;
      qDebug("bFPGAEn true----------------------");
      return;
    }
  }
  qDebug("bFPGAEn false----------------------");
  gParams.bFPGAEn = false;
}

/*!
 * \brief
 * \param array
 */
void MyAnalysis::_analysisShapeParams(QByteArray array)
{
  int camId = (uchar)array[39];
  gParams.nShapeUsePre = (uchar)array[PKT_CMD_DATA_1];
  gParams.nShapeCutRow = (uchar)array[PKT_CMD_DATA_2];

  for (int i = 0; i < 2; i++) {
    gParams.sShapeArith[camId][i].bEn =
        (uchar)array[PKT_CMD_DATA_3 + i * 5] > 0 ? true : false;
    gParams.sShapeArith[camId][i].nMin =
        array[PKT_CMD_DATA_3 + i * 5 + 1] * 256 +
        array[PKT_CMD_DATA_3 + i * 5 + 2];
    gParams.sShapeArith[camId][i].nMax =
        array[PKT_CMD_DATA_3 + i * 5 + 3] * 256 +
        array[PKT_CMD_DATA_3 + i * 5 + 4];
  }

  gParams.sShapeArith[camId][SHAP_LENGTH].nMin =
      array[PKT_CMD_DATA_13] * 256 + array[PKT_CMD_DATA_14];
  gParams.sShapeArith[camId][SHAP_LENGTH].nMax =
      array[PKT_CMD_DATA_15] * 256 + array[PKT_CMD_DATA_16];
  printf("SHAP_LENGTH en=%d min = %d,  max = %d\n",
         gParams.sShapeArith[camId][SHAP_LENGTH].bEn ? 1 : 0,
         gParams.sShapeArith[camId][SHAP_LENGTH].nMin,
         gParams.sShapeArith[camId][SHAP_LENGTH].nMax);
  fflush(0);

  gParams.sShapeArith[camId][SHAP_WIDTH].bEn =
      (uchar)array[PKT_CMD_DATA_17] > 0 ? true : false;
  gParams.sShapeArith[camId][SHAP_WIDTH].nMin =
      array[PKT_CMD_DATA_18] * 256 + array[PKT_CMD_DATA_19];
  gParams.sShapeArith[camId][SHAP_WIDTH].nMax =
      array[PKT_CMD_DATA_20] * 256 + array[PKT_CMD_DATA_21];
}

void MyAnalysis::_analysisStatisticQuery(QByteArray array)
{
  int pNum[ARITH_MAX];
  uchar nCamIdx = (uchar)array[PKT_CMD_DATA_1];
  memcpy(pNum, gParams.pLblNum[nCamIdx], sizeof(pNum));
  memset(gParams.pLblNum[nCamIdx], 0, ARITH_MAX * sizeof(int));

  QByteArray data = _getByteArray(DATA_SIZE_STATISTICS);
  for (int i = 0; i < ARITH_MAX; i++) {
    data[i * 4] = ((pNum[i] >> 24) & 0x000000ff);
    data[i * 4 + 1] = ((pNum[i] >> 16) & 0x000000ff);
    data[i * 4 + 2] = ((pNum[i] >> 8) & 0x000000ff);
    data[i * 4 + 3] = (pNum[i] & 0x000000ff);
  }
  _writeData(CMD_STATISTIC_QUERY, data);
}

void MyAnalysis::_analysisWipe(QByteArray array)
{
  if ((uchar)array[PKT_CMD_DATA_1] == 0x01) { // start wipe
    gParams.bStatisticEnable = false;
  } else if ((uchar)array[PKT_CMD_DATA_1] == 0x02) { // end wipe
    gParams.bStatisticEnable = true;
  }
}

void MyAnalysis::_analysisLabelImgSaveEn(QByteArray array)
{
  for (int i = 0; i < ARITH_MAX; i++) {
    gParams.bSaveEn[i] = (uchar)array[PKT_CMD_DATA_1 + i];
  }
}

/**
 * @brief MyAnalysis::解析仿真状态
 * @param array
 */
void MyAnalysis::_analysisSimState(QByteArray array)
{
  if (gParams.bSimulate)
    return;

  int length = (uchar)array[PKT_CMD_DATA_1];
  gParams.simList.clear();
  for (int i = 0; i < length; ++i) {
    int tmp = (uchar)array[PKT_CMD_DATA_2 + 2 * i] * 256 +
              (uchar)array[PKT_CMD_DATA_2 + 2 * i + 1];
    gParams.simList.push_back(tmp);
    printf("sim %d\t", tmp);
  }
  fflush(0);

  if (length > 0) {
    gParams.bSimulate = true;
    emit sigSimulate();
  }
}

/*!
 * \brief 打印数据包
 * \param pkt
 */
void MyAnalysis::_printPacket(QByteArray pkt)
{
#if PRINT_CMD
  printf("W(%d): ", pkt.size());
  int nSize = pkt.size() > PRINT_LEN ? PRINT_LEN : pkt.size();
  for (int i = 0; i < nSize; i++) {
    printf("%02x ", (uchar)pkt[i]);
  }
  printf("\n");
  fflush(0);
#else
  Q_UNUSED(pkt)
#endif
}

/*!
 * \brief 获取空的字符数组
 * \param nSize：大小
 */
QByteArray MyAnalysis::_getByteArray(int nSize)
{
  QByteArray data;
  data.resize(nSize);
  data.fill(0);
  return data;
}

/*!
 * \brief 删除旧标记图像目录
 */
void MyAnalysis::_deleteOldLabelImgDir()
{
  QDir dir(IMG_DIR);
  QFileInfoList list = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
  foreach (QFileInfo info, list) {
    //! 删除一周前的目录
    if (info.lastModified().addDays(7) < QDateTime::currentDateTime()) {
      dir.setPath(info.absoluteFilePath());
      dir.removeRecursively();
    }
  }
}

/*!
 * \brief 重置升级信息
 */
void MyAnalysis::_resetgUpgradeInfo()
{
  m_nFileCount = 0;
  m_nFileIndex = 0;
  m_bFileComplete = false;
  m_nUpgradeStat = UPGRADE_NULL;
  m_data.clear();
}

/*!
 * \brief 发送日志
 */
void MyAnalysis::_sendLog()
{
  QFile file(LOG_FILE);
  if (file.open(QIODevice::ReadOnly)) {
    QByteArray data = file.readAll();
    int nSize = data.size();
    if (nSize > 0) {
      int nTotal = nSize / LOG_PKT_VALID_LEN;
      int nLeft = nSize % LOG_PKT_VALID_LEN;
      nTotal = (nLeft > 0) ? nTotal + 1 : nTotal;
      for (int i = 0; i < nTotal; i++) {
        int nValid = LOG_PKT_VALID_LEN;
        if (nLeft > 0 && i == (nTotal - 1)) {
          nValid = nLeft;
        }
        _sendLogPacket(nTotal, i, data.mid(LOG_PKT_VALID_LEN * i, nValid));
        gFlow.msleep(10);
      }
      return;
    }
  }
  _sendLogPacket(0, 0, QByteArray());
}

/*!
 * \brief 发送日志-单个包
 * \param nTotal
 * \param nId
 * \param data
 */
void MyAnalysis::_sendLogPacket(int nTotal, int nId, QByteArray data)
{
  QByteArray array = _getByteArray(LOG_PKT_LEN);
  array[0] = (uchar)(nTotal / 256);
  array[1] = (uchar)(nTotal % 256);
  array[2] = (uchar)(nId / 256);
  array[3] = (uchar)(nId % 256);
  array[4] = (uchar)(data.size() / 256);
  array[5] = (uchar)(data.size() % 256);
  array.replace(6, data.size(), data);
  _writeData(CMD_EXPORT_LOG, array);
}

/*!
 * \brief 命令回报
 * \param nCmd
 * \param data
 */
void MyAnalysis::_writeData(int nCmd, QByteArray data)
{
  QByteArray pkt = gFlow.packetData(MODULE_SOC, m_nAddr, nCmd, data);
  _printPacket(pkt);

#ifdef UDP_TRANSFER
  m_socket->writeDatagram(pkt, QHostAddress(IP_DST), PORT_CMD);
#elif defined USB_TRANSFER
  emit sigSendUsbData(pkt.data(), pkt.size());
#endif
}

/*!
 * \brief 发送无效数据包
 */
void MyAnalysis::_sendUnusedPacket()
{
  //! 第1次传输大UDP大包时下发100帧无效数据,解决RK板数据下发异常问题
  if (m_bFirst) {
    m_bFirst = false;
    for (int i = 0; i < 100; i++) {
      QByteArray pkt = _getByteArray(PKT_SIZE_UPLOAD_IMAGE);
      m_socket->writeDatagram(pkt, QHostAddress(IP_DST), PORT_CMD);
      gFlow.msleep(10);
    }
  }
}

void MyAnalysis::_analysisRiceArithData(QByteArray array)
{
  int nDataLen = (uchar)array[PKT_CMD_DATA_1];
  QByteArray data = array.mid(PKT_CMD_DATA_2, nDataLen);
  QString str = data;
  QStringList strList = str.split("/");

  QList<double> valueList;
  for (int i = 0; i < strList.size(); ++i) {
    string str = QString(strList[i]).toStdString();
    valueList << atof(str.c_str());
  }

  struArithRice *pStrAlgRice = &(gParams.strAlgRice);
  for (int i = 0; i < strList.size(); i++) {
    if (0 == i)
      pStrAlgRice->nSen[LIGHT_YELLOW] = valueList[0];
    else if (1 == i)
      pStrAlgRice->nSen[DARK_YELLOW] = valueList[1];
    else if (2 == i)
      pStrAlgRice->fOtherKindSen[0] = valueList[2];
    else if (3 == i)
      pStrAlgRice->fOtherKindSen[1] = valueList[3];
    else if (4 == i)
      pStrAlgRice->nSen[SICKNESS] = valueList[4];
    else if (5 == i)
      pStrAlgRice->fDarkSen[0] = valueList[5];
    else if (6 == i)
      pStrAlgRice->fDarkSen[1] = valueList[6];
    else if (7 == i)
      pStrAlgRice->nSen[BELLY_WHITE] = valueList[7];
  }

  printf("Arith:lightYellow-%f,darkYellow-%f,otherkind1-%f,otherkind2-%f,"
         "sickness-%f,dark1-%f,dark2-%f,white-%f\n",
         pStrAlgRice->nSen[LIGHT_YELLOW], pStrAlgRice->nSen[DARK_YELLOW],
         pStrAlgRice->fOtherKindSen[0], pStrAlgRice->fOtherKindSen[1],
         pStrAlgRice->nSen[SICKNESS], pStrAlgRice->fDarkSen[0],
         pStrAlgRice->fDarkSen[1], pStrAlgRice->nSen[BELLY_WHITE]);
}

void MyAnalysis::_analysisRiceArithData2(QByteArray array)
{
  int nDataLen = (uchar)array[PKT_CMD_DATA_1];
  QByteArray data = array.mid(PKT_CMD_DATA_2, nDataLen);
  QString str = data;
  QStringList strList = str.split("/");

  QList<double> valueList;
  for (int i = 0; i < strList.size(); ++i) {
    string str = QString(strList[i]).toStdString();
    valueList << atof(str.c_str());
  }

  struArithRice *pStrAlgRice = &(gParams.strAlgRice);
  for (int i = 0; i < strList.size(); i++) {
    if (0 == i)
      pStrAlgRice->nSen[CORE_WHITE] = valueList[0];
    if (1 == i)
      pStrAlgRice->bErrorNotWhite = (valueList[1] > 0);
    if (2 == i)
      pStrAlgRice->holeWhiteGrade = valueList[2];
    else if (3 == i)
      pStrAlgRice->fZGMRedLineThr = valueList[3];
    else if (4 == i)
      pStrAlgRice->fHoneyRiceGrayThr1 = valueList[4];
    else if (5 == i)
      pStrAlgRice->fHoneyRiceGrayThr2 = valueList[5];
    else if (6 == i)
      pStrAlgRice->fDarkSen[2] = valueList[6];
    else if (7 == i)
      pStrAlgRice->fRedLineSen = valueList[7];
  }
}

void MyAnalysis::_analysisRiceArithData3(QByteArray array)
{
  int nDataLen = (uchar)array[PKT_CMD_DATA_1];
  QByteArray data = array.mid(PKT_CMD_DATA_2, nDataLen);
  QString str = data;
  QStringList strList = str.split("/");

  QList<double> valueList;
  for (int i = 0; i < strList.size(); ++i) {
    string str = QString(strList[i]).toStdString();
    valueList << atof(str.c_str());
  }

  struArithRice *pStrAlgRice = &(gParams.strAlgRice);
  for (int i = 0; i < strList.size(); i++) {
    if (0 == i)
      pStrAlgRice->bEdgeWhiteRice = (valueList[0] > 0);
    if (1 == i)
      pStrAlgRice->nEdgeWhiteThr = valueList[1];
  }

  printf("Arith:bEdge-%d,EdgeThr-%d\n", pStrAlgRice->bEdgeWhiteRice,
         pStrAlgRice->nEdgeWhiteThr);
}

void MyAnalysis::_analysisParboilArithData(QByteArray array)
{
  int nDataLen = (uchar)array[PKT_CMD_DATA_1];
  QByteArray data = array.mid(PKT_CMD_DATA_2, nDataLen);
  QString str = data;
  QStringList strList = str.split("/");

  QList<double> valueList;
  for (int i = 0; i < strList.size(); ++i) {
    string str = QString(strList[i]).toStdString();
    valueList << atof(str.c_str());
  }

  struArithRice *pStrAlgRice = &(gParams.strAlgRice);
  for (int i = 0; i < strList.size(); i++) {
    if (0 == i)
      pStrAlgRice->nHeiBanSen = valueList[0];
    else if (1 == i)
      pStrAlgRice->nZGMWhiteThr = valueList[1];
    else if (2 == i)
      pStrAlgRice->fZGMDarkYellowSen = valueList[2];
    else if (3 == i)
      pStrAlgRice->nHeiBanRateSen = valueList[3];
    else if (4 == i)
      pStrAlgRice->nHeiDianSen = valueList[4];
    else if (5 == i)
      pStrAlgRice->fZGMYellowThr = valueList[5];
    else if (6 == i)
      pStrAlgRice->fZGMLineThr = valueList[6];
    else if (7 == i)
      pStrAlgRice->fDamageSen = valueList[7];
  }

  printf("Arith:nHeiBanSen-%d,nZGMWhiteThr-%d,fZGMDarkYellowSen-%f,"
         "nHeiBanRateSen-%f,nHeiDianSen-%d,fZGMYellowThr-%f\n",
         pStrAlgRice->nHeiBanSen, pStrAlgRice->nZGMWhiteThr,
         pStrAlgRice->fZGMDarkYellowSen, pStrAlgRice->nHeiBanRateSen,
         pStrAlgRice->nHeiDianSen, pStrAlgRice->fZGMYellowThr);
}

void MyAnalysis::_analysisBrownArithData(QByteArray array)
{
  int nDataLen = (uchar)array[PKT_CMD_DATA_1];
  QByteArray data = array.mid(PKT_CMD_DATA_2, nDataLen);
  QString str = data;
  QStringList strList = str.split("/");

  QList<double> valueList;
  for (int i = 0; i < strList.size(); ++i) {
    string str = QString(strList[i]).toStdString();
    valueList << atof(str.c_str());
  }

  struArithBrown *pStrAlgBrown = &(gParams.strAlgBrown);
  struArithRice *pStrAlgRice = &(gParams.strAlgRice);
  for (int i = 0; i < strList.size(); i++) {
    if (0 == i)
      pStrAlgBrown->fWhiteThr = valueList[0];
    else if (1 == i)
      pStrAlgBrown->nBwsThr = valueList[1];
    else if (2 == i)
      pStrAlgBrown->fYellowThr = valueList[2];
    else if (3 == i)
      pStrAlgBrown->fYellowRate = valueList[3];
    else if (4 == i)
      pStrAlgBrown->fWhiteRate = valueList[4];
    else if (5 == i) {
      pStrAlgBrown->fBlackPaddyThr = valueList[5];
      pStrAlgRice->fBranDegreeThr = valueList[5];
    } else if (6 == i) {
      pStrAlgBrown->fBlackSpotPaddy = valueList[6];
      pStrAlgRice->nSen[DARK_YELLOW] = valueList[6];
    } else if (7 == i) {
      pStrAlgBrown->fImmature = valueList[7];
      pStrAlgRice->nSen[LIGHT_YELLOW] = valueList[7];
    } else if (8 == i)
      pStrAlgBrown->fMutantContant = valueList[8];
    else if (9 == i)
      pStrAlgBrown->fSpiralThr = valueList[9];
  }

  printf("Arith:fWhiteThr-%f,nBwsThr-%d,fYellowThr-%f,fYellowRate-%f,"
         "fWhiteRate-%f,fBlackThr-%f,fBlackSpot-%f,"
         "fImmature-%f,fMutantContant-%f,fSpiralThr-%f,fBranDegreeThr-%f\n",
         pStrAlgBrown->fWhiteThr, pStrAlgBrown->nBwsThr,
         pStrAlgBrown->fYellowThr, pStrAlgBrown->fYellowRate,
         pStrAlgBrown->fWhiteRate, pStrAlgBrown->fBlackPaddyThr,
         pStrAlgBrown->fBlackSpotPaddy, pStrAlgBrown->fImmature,
         pStrAlgBrown->fMutantContant, pStrAlgBrown->fSpiralThr,
         pStrAlgRice->fBranDegreeThr);
}

void MyAnalysis::_analysisPaddyArithData(QByteArray array)
{
  int nDataLen = (uchar)array[PKT_CMD_DATA_1];
  QByteArray data = array.mid(PKT_CMD_DATA_2, nDataLen);
  QString str = data;
  QStringList strList = str.split("/");

  QList<double> valueList;
  for (int i = 0; i < strList.size(); ++i) {
    string str = QString(strList[i]).toStdString();
    valueList << atof(str.c_str());
  }

  strPaddyArith *pStrAlgPaddy = &(gParams.sPaddyArith);
  struArithBrown *pStrAlgBrown = &(gParams.strAlgBrown);
  for (int i = 0; i < strList.size(); i++) {
    if (0 == i)
      pStrAlgPaddy->LightGreen = (valueList[0] == 1) ? true : false;
    else if (1 == i)
      pStrAlgPaddy->DeepGreen = (valueList[1] == 1) ? true : false;
    else if (2 == i)
      pStrAlgPaddy->Mutant = (valueList[2] == 1) ? true : false;
    else if (3 == i)
      pStrAlgBrown->fGreenPaddy = valueList[3];
    else if (4 == i)
      pStrAlgBrown->fDeepGreenPaddy = valueList[4];
  }

  printf("Arith:LightGreen-%d,DeepGreen-%d,Mutant-%d,fGreenPaddy-%f,"
         "fDeepGreenPaddy-%f\n",
         pStrAlgPaddy->LightGreen, pStrAlgPaddy->DeepGreen,
         pStrAlgPaddy->Mutant, pStrAlgBrown->fGreenPaddy,
         pStrAlgBrown->fDeepGreenPaddy);
}

void MyAnalysis::_analysisPaddyArithData2(QByteArray array)
{
  int nDataLen = (uchar)array[PKT_CMD_DATA_1];
  QByteArray data = array.mid(PKT_CMD_DATA_2, nDataLen);
  QString str = data;

  gParams.sPaddyArith.vPaddyEn.clear();
  for (int i = 0; i < 40; ++i) {
    gParams.sPaddyArith.vPaddyEn.push_back(1);
  }
  bool ok;
  for (int i = 0; i < str.size() && i < 40; ++i) {
    gParams.sPaddyArith.vPaddyEn[i] = str.mid(i, 1).toInt(&ok, 10);
    printf("paddy no %d-%d\n", i, gParams.sPaddyArith.vPaddyEn[i]);
  }
}

void MyAnalysis::_analysisDemesticPaddyArithData(QByteArray array)
{
  int nDataLen = (uchar)array[PKT_CMD_DATA_1];
  QByteArray data = array.mid(PKT_CMD_DATA_2, nDataLen);
  QString str = data;
  QStringList strList = str.split("/");

  QList<double> valueList;
  for (int i = 0; i < strList.size(); ++i) {
    string str = QString(strList[i]).toStdString();
    valueList << atof(str.c_str());
  }

  struArithBrown *pStrAlgBrown = &(gParams.strAlgBrown);
  for (int i = 0; i < strList.size(); i++) {
    if (0 == i)
      pStrAlgBrown->fBlackPaddyThr = valueList[0];
    else if (1 == i)
      pStrAlgBrown->fBlackSpotPaddy = valueList[1];
    else if (2 == i)
      pStrAlgBrown->fMoldyPaddytThr = valueList[2];
    else if (3 == i)
      pStrAlgBrown->fBaoYaThr = valueList[3];
    else if (4 == i)
      pStrAlgBrown->fZhongYaThr = valueList[4];
    else if (5 == i) {
      pStrAlgBrown->fChangYaThr = valueList[5];
    } else if (6 == i)
      pStrAlgBrown->fDeepGreenPaddy = valueList[6];
    else if (7 == i)
      pStrAlgBrown->fBrownThr = valueList[7];
  }

  printf("Arith:fBlackPaddyThr-%f,fBlackSpotPaddy-%f,fMoldyPaddytThr-%f,"
         "fBaoYaThr-%f,fZhongYaThr-%f,fChangYaThr-%f,fDeepGreenPaddy-%f,"
         "fBrownThr-%f\n",
         pStrAlgBrown->fBlackPaddyThr, pStrAlgBrown->fBlackSpotPaddy,
         pStrAlgBrown->fMoldyPaddytThr, pStrAlgBrown->fBaoYaThr,
         pStrAlgBrown->fZhongYaThr, pStrAlgBrown->fChangYaThr,
         pStrAlgBrown->fDeepGreenPaddy, pStrAlgBrown->fBrownThr);
}

void MyAnalysis::_analysisDemesticPaddyArithData2(QByteArray array)
{
  int nDataLen = (uchar)array[PKT_CMD_DATA_1];
  QByteArray data = array.mid(PKT_CMD_DATA_2, nDataLen);
  QString str = data;
  QStringList strList = str.split("/");

  QList<double> valueList;
  for (int i = 0; i < strList.size(); ++i) {
    string str = QString(strList[i]).toStdString();
    valueList << atof(str.c_str());
  }

  struArithBrown *pStrAlgBrown = &(gParams.strAlgBrown);
  for (int i = 0; i < strList.size(); i++) {
    if (0 == i)
      pStrAlgBrown->fImmature = valueList[0];
    else if (1 == i)
      pStrAlgBrown->fContaminantThr = valueList[1];
    else if (2 == i)
      pStrAlgBrown->fErroImgThr = valueList[2];
    else if (3 == i)
      pStrAlgBrown->fSpiralThr = valueList[3];
  }

  printf("Arith:fImmature-%f,fContaminantThr-%f,fErroImgThr-%f,fSpiralThr-%f\n",
         pStrAlgBrown->fImmature, pStrAlgBrown->fContaminantThr,
         pStrAlgBrown->fErroImgThr, pStrAlgBrown->fSpiralThr);
}
