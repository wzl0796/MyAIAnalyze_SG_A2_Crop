#include "myusbthread.h"
#include "sys/time.h"

#include "sched.h"
#include <pthread.h>
#include <unistd.h>
#include <sys/syscall.h>

static int nRunningReadTrans = 0;
static unsigned char *pReadyData = nullptr;
static int nReadyDataLen = 0;
static int lastReadTransStatus = -1;
static int nRsvCommandCount = 0;

void printBufferInHex(const uchar *buffer, int len) {
    for (int i=0; i<len; i++) {
        printf("%02x ", buffer[i]);
    }
    printf("\n");
}

double getTimeCost(timeval* tStart, timeval* tEnd){
    double time_cost = 1000000*(tEnd->tv_sec - tStart->tv_sec) + tEnd->tv_usec - tStart->tv_usec;
    time_cost = time_cost / 1000; // ms
    return time_cost;
}

static int LIBUSB_CALL hotplug_callback(libusb_context* ctx, libusb_device *dev, libusb_hotplug_event event, void* user_data)
{
    int* usb_attached = (int*)user_data;

    if (LIBUSB_HOTPLUG_EVENT_DEVICE_ARRIVED == event) {
        *usb_attached = USB_DEVICE_ATTACHED;
        printf("hotplug_callback: usb device arrived !\n");
        return 0; // callback to be registered
    }
    else if (LIBUSB_HOTPLUG_EVENT_DEVICE_LEFT == event) {
        *usb_attached = USB_DEVICE_DETACHED;
        printf("hotplug_callback: usb device left !\n");
        return 0;
    }
    else {
        printf("hotplug event not supported\n");
        fflush(0);
    }

    return 0;
}

void MyUsbThread::handleAnycTransfer() {
    switch (lastReadTransStatus)
    {
        case LIBUSB_TRANSFER_COMPLETED:
            m_pReadBuffer=pReadyData; 
            m_ReadDataSize=nReadyDataLen;
            ReadData();
            break;
        case LIBUSB_TRANSFER_STALL:
            printf("Stall Detected, Clear Halt for Ep_in.\n");
            libusb_clear_halt(m_usbDevice.handle, m_usbDevice.endpoint_in);
            break;
        case LIBUSB_TRANSFER_TIMED_OUT:
            //printf("Read Transfer Timeout\n");
            break;
        case LIBUSB_TRANSFER_NO_DEVICE:
            printf("No Device in Transfer Process!\n");
            m_nUsbAttachStatus = USB_DEVICE_DETACHED;
            break;
        default:
            printf("Other Transfer Status: %d\n", lastReadTransStatus);
            break;
    }
}

void _usbReadAync(struct libusb_transfer* transfer) {
    nRunningReadTrans --;
    MyUsbThread* myusb = reinterpret_cast<MyUsbThread*>(transfer->user_data);
    if (! myusb->isRunning()) return;

    if (transfer->status == LIBUSB_TRANSFER_COMPLETED) {
        nReadyDataLen = transfer->actual_length;
        pReadyData = transfer->buffer;
    }
    lastReadTransStatus = transfer->status;

    myusb->handleAnycTransfer();

    libusb_submit_transfer(transfer); // resubmit in any case
    nRunningReadTrans ++;
}

void checkLibusbRst(int rst, const char* notice_success, const char* notice_fail, int exit) 
{
    if (rst < 0) {
        if (0 != notice_fail[0]){
            printf("%s. ERROR CODE: %d\n", notice_fail, rst);
            fflush(0);
        }
        if (0 != exit) {
            libusb_exit(NULL);
            printf("libusb exit!!! %s\n", notice_fail);
            fflush(0);
            // std::exit(0);
        }
    }else{
        if (0 != notice_success[0]){
            printf("%s, code: %d\n", notice_success, rst);
            fflush(0);
        }
    }
}

MyUsbThread::MyUsbThread(uint vid, uint pid) 
{
    int prio = 99;
    sched_setscheduler(0, SCHED_FIFO, (struct sched_param*) &prio);

#if 1
    cpu_set_t mask;
    CPU_ZERO(&mask);
    CPU_SET(6, &mask);
    pid_t tid = static_cast<pid_t>(syscall(SYS_gettid));
    int syscallres = sched_setaffinity(tid, sizeof(mask), &mask);
    if (syscallres) {
        printf("Failed to set affinity, cpu=6\n");
    }
#endif

    m_pReadBuffer = new uchar[USB_MAX_READ_SIZE];
    m_pCommandBuffer = new uchar[USB_MAX_READ_SIZE];
    m_bRunning = false;
    m_nLastRowNum = 0;
    m_nUsbVid = vid;
    m_nUsbPid = pid;

    m_nUsbAttachStatus = -1;
    m_nTimeOutCount = 0;
    buf_idx = 0;
    buf_idx_bd = 0;
    int nPackLen = gParams.resolution * gParams.nPktRow * gParams.pixelDepth;
    setPackLen(nPackLen);

    for (int i=0; i<READ_TRANSFER_NUM; i++) {
        m_readTransfers[i] = nullptr;
        m_pReadTransferBuf[i] = (unsigned char*)malloc(USB_MAX_READ_SIZE*sizeof(unsigned char));
    }
}

MyUsbThread::~MyUsbThread() 
{
    m_bRunning = false;
    delete[] m_pReadBuffer;
    delete[] m_pCommandBuffer;
    usbClose();
    libusb_exit(NULL);
}

void MyUsbThread::setPackLen(int nSize)
{
    //m_nPackDataLen = nSize;
    m_nPackDataLen = gParams.resolution * gParams.nPktRow * gParams.pixelDepth;
    m_nPackDataLenBad = gParams.resolution * gParams.nPktRow/gParams.nFPGABadDataR;
}

int MyUsbThread::usbReadSync()
{
    int size = 0, errcode = -1;
    if(m_usbDevice.handle){
        libusb_device_handle* handle = m_usbDevice.handle;
        uint8_t endpoint_in = m_usbDevice.endpoint_in;
        errcode = libusb_bulk_transfer(handle, endpoint_in, m_pReadBuffer, USB_MAX_READ_SIZE, &size, USB_RW_TIMEOUT);

        if (errcode < 0){
            gFlow.printInfo(QString("read error: %1").arg(libusb_strerror((enum libusb_error)errcode)));

            if(errcode == LIBUSB_ERROR_PIPE || errcode == LIBUSB_ERROR_IO || errcode == LIBUSB_ERROR_NO_DEVICE){
                libusb_clear_halt(m_usbDevice.handle, m_usbDevice.endpoint_in);
                printf("detetced stall, reset endpoint %02x\n", m_usbDevice.endpoint_in);
                fflush(0);
            }
            return errcode;
        }
    }
    return size; 
}

int MyUsbThread::usbWriteSync(uchar* pData, int nSize)
{
    int size = 0, errcode;
    libusb_device_handle* handle = m_usbDevice.handle;
    uint8_t endpoint_out = m_usbDevice.endpoint_out;

    if(handle == nullptr){
        printf(" handle nullptr\n");
        fflush(0);
        return -1;
    }

    errcode = libusb_bulk_transfer(handle, endpoint_out, pData, nSize, &size, USB_RW_TIMEOUT);

    if (errcode < 0){
        printf("write error: %s\n", libusb_strerror((enum libusb_error)errcode));
        fflush(0);
        return -1;
    }

    return size; 
}

void MyUsbThread::run()
{
    m_bRunning = true;

RUN_START:
    usbInit();
    m_nTimeOutCount = 0;
    printf("Usb start ----- Status: %d ! \n", m_nUsbAttachStatus);
    fflush(0);

    while (m_bRunning) {
        if (libusb_handle_events(NULL) != LIBUSB_SUCCESS) {
            printf("handle libusb evenets failed\n");
            continue;
        }

        switch (m_nUsbAttachStatus)
        {
            case USB_DEVICE_CONNECTED:
                continue;
            case USB_DEVICE_ATTACHED:
                printf("USB DEVICE ATTACHED !\n");
            case USB_DEVICE_DETACHED:
                printf("USB DEVICE DETACHED !\n");
                for (int i=0; i<READ_TRANSFER_NUM; i++) {
                    if (m_readTransfers[i]) {
                        libusb_cancel_transfer(m_readTransfers[i]);
                        libusb_free_transfer(m_readTransfers[i]);
                        m_readTransfers[i] = nullptr;
                        printf("cancel and free existing transfer %d\n", i);
                    }
                }
                //usbClose();
                libusb_exit(NULL);
                goto RUN_START;
            default:
                printf("USB DEVICE STATUS ERROR\n");
                break;
        }
    }

    for (int i=0; i<READ_TRANSFER_NUM; i++) {
        if (m_readTransfers[i]) libusb_free_transfer(m_readTransfers[i]);
        if (m_pReadTransferBuf) free((void*)m_pReadBuffer[i]);
    }
}

/*!
 * \brief 清空统计数据
 */
void MyUsbThread::clearStatistics()
{
    for(int i = 0; i < MAX_CAM; ++i) {
        m_nRcv[i] = 0;
        m_nCorrect[i] = 0;
        m_bFirst[i] = true;
        m_nMiss[i] = 0;
    }
}

uint MyUsbThread::ReadData()
{
    gParams.nTotalCout ++;

    int readsize = m_ReadDataSize;
    if (readsize < 44) {
        return readsize;
    }

    //printBufferInHex(m_pReadBuffer, (readsize > 50) ? 50:readsize);
    uint type = _getDataType(m_pReadBuffer, readsize);

    if (DATATYPE_IMG == type) {
        uchar* pData = m_pReadBuffer;

        //! 判断接收长度
        int pkt_len = gParams.nImgWid*INFRA_TYPE*gParams.rowsPerUdpPkt+PKT_IMG_DATA_1;
        if (m_ReadDataSize < pkt_len
        || (uchar)pData[PKT_IMG_HEADER_1] != 0xAA
        || (uchar)pData[PKT_IMG_HEADER_2] != 0xAA
        || (uchar)pData[PKT_IMG_HEADER_3] != 0xAA
        || (uchar)pData[PKT_IMG_HEADER_4] != 0xAA) {
            return readsize;
        }

        uint nRow = _getRowNum(pData);
        if(gParams.bBigPic){
            _analyzeData_256(pData);
        }else{
            _analyzeData(pData);
        }
//        emit sigUsbImgDataReceived(buf_idx, nRow);
       // printf("recv imgData row=%d \n", nRow);
       // fflush(0);

    }else if (DATATYPE_BAD == type) {
        uchar* pData = m_pReadBuffer;
        uint nRow = _getRowNum(pData);
//        printf("recv BadData row=%d \n", nRow);
//        fflush(0);
//        printBufferInHex(m_pReadBuffer, (readsize > 50) ? 50:readsize);

//        memcpy(gBuffer.pDataUsbBad[buf_idx_bd], pData + PKT_IMG_DATA_1, m_nPackDataLenBad);

        emit sigUsbBadDataReceived(buf_idx_bd, nRow);
        buf_idx_bd = (buf_idx_bd + 1) % (4*PORT_NUM);

    }else if (DATATYPE_COMMAND == type) {
        readsize = (readsize > USB_MAX_READ_SIZE) ? USB_MAX_READ_SIZE : readsize;
        uchar* pData = &m_pCommandBuffer[PKT_CMD_LEN * nRsvCommandCount];
        nRsvCommandCount++;
        if (nRsvCommandCount == 100) {
            nRsvCommandCount = 0;
        }
        memcpy(pData, m_pReadBuffer, readsize);
#ifdef DEBUG
        printf("recv ---[%d] :", readsize);
        printBufferInHex(pData, (readsize > 50) ? 50:readsize);
#endif

        emit sigUsbCommandReceived(pData, readsize);
    }else {
        printf("recv [%d] :", readsize);
        printBufferInHex(m_pReadBuffer, (readsize > 50) ? 50:readsize);
    }
    return readsize;
}

/*!
 * \brief 图像获取
 */
void MyUsbThread::_analyzeData(uchar *pData)
{
    int index = pData[7];
    int row = pData[8]*256 + pData[9];
    memcpy(gBuffer.pDataUsb[index]+m_nRcv[index]*IMG_ROW_BYTES, pData+PKT_IMG_DATA_1, IMG_ROW_BYTES*gParams.rowsPerUdpPkt);

    m_nRcv[index] += 4;
    calcLossAndRepair(index, row);

    if (m_nRcv[index] >= IMG_ROW) {
        memcpy(gBuffer.pDataUpload[index]+gParams.nImgRcv[index]*IMG_ROW*IMG_ROW_BYTES,
               gBuffer.pDataUsb[index], IMG_ROW*IMG_ROW_BYTES);

        if(0 == index)
            ++gParams.nImgNum;

        ++gParams.nDisplayNum[index];

        ++gParams.nImgRcv[index];
        if(gParams.nImgRcv[index] >= BUFFER_SIZE)
            gParams.nImgRcv[index] = 0;
        m_nRcv[index] = 0;
    }
}

void MyUsbThread::_analyzeData_256(uchar *pData)
{
    int index = pData[7];
    int row = pData[8]*256 + pData[9];
    memcpy(gBuffer.pDataUsb[index]+m_nRcv[index]*IMG_PIXEL_256*INFRA_TYPE,pData+PKT_IMG_DATA_1,IMG_PIXEL_256*INFRA_TYPE*2);

    m_nRcv[index]+=2;
    calcLossAndRepair(index, row);

    if (m_nRcv[index] >= IMG_ROW_256) {
        memcpy(gBuffer.pDataUpload[index]+gParams.nImgRcv[index]*IMG_ROW_256*IMG_PIXEL_256*INFRA_TYPE,
               gBuffer.pDataUsb[index], IMG_ROW_256*IMG_PIXEL_256*INFRA_TYPE);

        if(0 == index)
            ++gParams.nImgNum;

        ++gParams.nImgRcv[index];
        ++gParams.nDisplayNum[index];
        if(gParams.nImgRcv[index] >= BUFFER_SIZE)
            gParams.nImgRcv[index] = 0;
        m_nRcv[index] = 0;
    }
}

void MyUsbThread::calcLossAndRepair(int index, int row)
{
    if(m_bFirst[index]) {
        m_nCorrect[index] = row;
        m_bFirst[index] = false;
    }
    else {
        m_nCorrect[index]++;
        if(m_nCorrect[index] > 255)
            m_nCorrect[index] -= 255;

        if(m_nCorrect[index] < row) {
            m_nMiss[index] += row - m_nCorrect[index];
            gFlow.printInfo(QString(" - Cam %1, row = %2, m_nReceive = %3").arg(index).arg(row).arg(m_nCorrect[index]));
            if(gParams.bBigPic){
                for(int i = 0; i < (row - m_nCorrect[index])*2; ++i) {
                    if(m_nRcv[index] >= IMG_ROW_256)break;
                    ++m_nRcv[index];
                }
            }else{
                for(int i = 0; i < (row - m_nCorrect[index])*4; ++i) {
                    if(m_nRcv[index] >= IMG_ROW)break;
                    ++m_nRcv[index];
                }
            }
        }
        m_nCorrect[index] = row;
    }
}

void MyUsbThread::sltSendUsbData(char* pData, int size)
{
    usbWriteSync((uchar*)pData, size);
#ifdef DEBUG
    printf("write [%d] :", size);
    printBufferInHex((uchar *)pData, (size > 50) ? 50:size);
    fflush(0);
#endif
}

bool lsusb_check(uint vid, uint pid) {
    FILE* fp = nullptr;
    fp = popen("lsusb", "r");
    if (!fp) {
        gFlow.saveInfo(QString("lsusb popen failed"));
        return false;
    }
    char rst[100];
    gFlow.saveInfo(QString("lsusb:"));
    bool bFound = false;
    char strVid[10];
    char strPid[10];
    sprintf(strVid, "%04x", vid);
    sprintf(strPid, "%04x", pid);

    while(fgets(rst, sizeof(rst), fp)) {
        gFlow.saveInfo(QString(rst));
        if(strstr(rst, strVid) != nullptr && strstr(rst, strPid)!= nullptr){
            bFound = true;
        }
    }
    return bFound;
}

void MyUsbThread::usbInit()
{
    int rst;
INIT:
    while(!lsusb_check(m_nUsbVid, m_nUsbPid)){
        sleep(2);
    }

    m_nUsbAttachStatus = -1;
    rst = libusb_init(NULL);
    if(rst < 0) {
        checkLibusbRst(rst, "libusb init successfully", "libusb init failed", 0);
        gFlow.saveInfo(QString("libusb init error !"));
    }
    rst = libusb_has_capability(LIBUSB_CAP_HAS_HOTPLUG);
    if(rst < 0) {
        checkLibusbRst(rst, "hotplug supported", "hotplug not supported", 0);
        gFlow.saveInfo(QString("LIBUSB_CAP_HAS_HOTPLUG not supported !"));
    }

    libusb_hotplug_callback_handle hp;
    rst = libusb_hotplug_register_callback(NULL,
                                           LIBUSB_HOTPLUG_EVENT_DEVICE_ARRIVED | LIBUSB_HOTPLUG_EVENT_DEVICE_LEFT,
                                           0,
                                           m_nUsbVid,
                                           m_nUsbPid,
                                           LIBUSB_HOTPLUG_MATCH_ANY,
                                           hotplug_callback,
                                           &m_nUsbAttachStatus,
                                           &hp);
    checkLibusbRst(rst, "callback function regist suceessfully", "callback function regist fail", 0);
    if (rst < 0) {
        libusb_exit(NULL);
        sleep(2);
        gFlow.saveInfo(QString("Goto init !"));
        goto INIT;
    }

    if (m_usbDevice.handle != nullptr) {
        printf("usb close\n");
        usbClose();
    }

    rst = getTargetUsbDevice();
    if(rst < 0){
        checkLibusbRst(rst, "get target device successfully", "failed to get target device", 0);
        gFlow.saveInfo(QString("Failed to find target usb device !"));

        libusb_exit(NULL);
        sleep(1);
        goto INIT;
    }

    m_nUsbAttachStatus = USB_DEVICE_CONNECTED;
    printf("usb device connected\n");
    fflush(0);

    if(m_usbDevice.handle == nullptr){
        printf(" m_usbDevice handle nullptr  %s\n");
        fflush(0);
        return ;
    }

    for (int i=0; i<READ_TRANSFER_NUM; i++) {
        m_readTransfers[i] = libusb_alloc_transfer(0);
        libusb_fill_bulk_transfer(m_readTransfers[i], m_usbDevice.handle, m_usbDevice.endpoint_in, m_pReadTransferBuf[i],
                                  USB_MAX_READ_SIZE, _usbReadAync, (void*)this, USB_RW_TIMEOUT);
        libusb_submit_transfer(m_readTransfers[i]);
    }
    nRunningReadTrans = READ_TRANSFER_NUM;
}

int MyUsbThread::usbOpen(libusb_device *pDevice)
{
    libusb_device_handle* handle = NULL;
    int r = libusb_open(pDevice, &handle);
    checkLibusbRst(r, "get usb device handle", "failed to get usb device handle", 0);
    if(r != LIBUSB_SUCCESS){
        return -1;
    }
    m_usbDevice.handle = handle;

    bool ep_found;
    libusb_config_descriptor* conf_desc;
    libusb_get_config_descriptor(pDevice, 0, &conf_desc);
    int nb_ifaces = conf_desc->bNumInterfaces;
    m_usbDevice.nb_ifaces = nb_ifaces;
    m_usbDevice.endpoint_in = 0;
    m_usbDevice.endpoint_out = 0;
    m_usbDevice.bus = libusb_get_bus_number(pDevice);
    m_usbDevice.addr = libusb_get_device_address(pDevice);
    for (int i=0; i<nb_ifaces; i++){
        r = libusb_claim_interface(handle, i);
        if (r != LIBUSB_SUCCESS){
            printf("failed to claim interface %d\n", i);
            fflush(0);
            continue;
        }
        ep_found = false;
        for (int j=0; j<conf_desc->interface[i].num_altsetting; j++){
            for (int k=0; k<conf_desc->interface[i].altsetting[j].bNumEndpoints; k++){
                const libusb_endpoint_descriptor* endpoint = &(conf_desc->interface[i].altsetting[j].endpoint[k]);
                if (endpoint->bmAttributes == LIBUSB_TRANSFER_TYPE_BULK){
                    ep_found = true;
                    if (endpoint->bEndpointAddress & LIBUSB_ENDPOINT_IN){
                        m_usbDevice.endpoint_in = endpoint->bEndpointAddress;
                        libusb_clear_halt(handle, m_usbDevice.endpoint_in);
                    }
                    else {
                        m_usbDevice.endpoint_out = endpoint->bEndpointAddress;
                        libusb_clear_halt(handle, m_usbDevice.endpoint_out);
                    }
                }
            }
        }

        if (!ep_found){
            libusb_release_interface(handle, i);
        }
    }

    libusb_free_config_descriptor(conf_desc);
    libusb_set_auto_detach_kernel_driver(handle, 1);

    if (m_usbDevice.endpoint_in == 0 || m_usbDevice.endpoint_out == 0){
        printf("failed to find endpoint\n");
        fflush(0);
        return -1;
    }

    libusb_reset_device(handle);
    return LIBUSB_SUCCESS;
}

int MyUsbThread::getTargetUsbDevice()
{
    libusb_device** target_usb_device;

    int rst = libusb_get_device_list(NULL, &target_usb_device);
    checkLibusbRst(rst, "get usb device list successfully", "failed to get usb device list", 0);

    int i = 0;
    libusb_device* dev;
    libusb_device_descriptor desc;
     bool bFound = false;
    while ((dev = target_usb_device[i++]) != NULL){
        int r = libusb_get_device_descriptor(dev, &desc);
        checkLibusbRst(r, "searching device ...", "failed to get device descriptor", 0);

        if (m_nUsbVid == desc.idVendor && m_nUsbPid == desc.idProduct) {
            printf("find target device-----------------------\n");
            fflush(0);
            rst = usbOpen(dev);
            bFound = true;
            break;
        }
    }
    
    libusb_free_device_list(target_usb_device, 1);

     if (!bFound) {
         printf("failed to find target device (Vid: %d  Pid: %d)\n", m_nUsbVid, m_nUsbPid);
         return -1;
     }

    return rst;
}

int MyUsbThread::usbClose()
{
    if (m_usbDevice.handle){
        for (int iface = 0; iface < m_usbDevice.nb_ifaces; iface++) {
            printf("Releasing interface %d...\n", iface);
            fflush(0);
            libusb_release_interface(m_usbDevice.handle, iface);
        }

        libusb_close(m_usbDevice.handle);
    }
    return LIBUSB_SUCCESS;
}


/*!
 * \brief: get image data row number
 * \param:
 * \return: row number
 */
uint MyUsbThread::_getRowNum(uchar *p)
{
    return (p[PKT_IMG_ROW_NUM_1] << 24)
            + (p[PKT_IMG_ROW_NUM_2] << 16)
            + (p[PKT_IMG_ROW_NUM_3] << 8)
            + p[PKT_IMG_ROW_NUM_4];

}

/*!
 * \brief: check dataType
 * \param:
 * \return: dataType
 */
uint MyUsbThread::_getDataType(uchar *p, int readsize)
{
    if(0xAA == p[PKT_IMG_HEADER_1]
            && 0xAA == p[PKT_IMG_HEADER_2]
            && 0xAA == p[PKT_IMG_HEADER_3]
            && 0xAA == p[PKT_IMG_HEADER_4]){
        return DATATYPE_IMG;
    }else if(0xAA == p[PKT_IMG_HEADER_1]
            && 0xAA == p[PKT_IMG_HEADER_2]
            && 0xAA == p[PKT_IMG_HEADER_3]
            && 0xAA == p[PKT_IMG_HEADER_4]
            && readsize == (m_nPackDataLenBad + 32) ){
        return DATATYPE_BAD;
    }else if(0xA5 == p[PKT_IMG_HEADER_1]
             && 0x5A == p[PKT_IMG_HEADER_2]
             && readsize == PKT_CMD_LEN){
        return DATATYPE_COMMAND;
    } else if(p[PKT_UPGRADE_HEADER_1] == 0xF0
              && p[PKT_UPGRADE_HEADER_2] == 0xA5
              && p[PKT_UPGRADE_MODULE_TYPE] == MODULE_SOC){
        return DATATYPE_COMMAND;
    }else {
        return 2;
    }
}

void MyUsbThread::sendStartSignal(usbDevice *dev){
    int command_len = 16;
    unsigned char command[16];
    command[0] = 0xa5;
    command[1] = 0xcc;
    command[2] = 0x00;
    command[3] = 0x01;
    for(int i=4; i<command_len; i++){
        command[i] = 0x00;
    }
    //int size = usb_write(dev, command, command_len, 2000);

    int size = usbWriteSync(command, command_len);

    if (size != command_len){
        printf("send start signal error\n");
        fflush(0);
    }else{
        printf("send start signal ok\n");
        fflush(0);
    }
}


void praseData( const char* src,
                char** const target,
                const int PACK_ROWS,
                const int IMG_NUM,
                const int IMG_WIDTH,
                const int FLAG) {

    // unsigned int udp_row = get_row_number(&src[8]);
    int p = 12;
    int row = 0;
    int p_row_start; // 记录每行行首位置

    //数据内部校验
    unsigned int* img_row = new unsigned int[IMG_NUM];
    memset(img_row, 0, 4);

    //逐行解析
    while (row < PACK_ROWS) {
        if (FLAG == 1) p_row_start = p;

        int img_i = row % IMG_NUM;
        printf("row %d\n", row);
        p += 4;
        unsigned char bg[] = {src[p], src[p+1], src[p+2]};
        p += 3;

        int col = 0;
        int row_bais = row * IMG_NUM*IMG_WIDTH*3;
        while (col < IMG_WIDTH) {
            int point_num = src[p] & 0x7f;
            int col_bias = col*3;
            if (src[p] & 0x80) {
                memcpy(&target[img_i][row_bais + col_bias], &src[p], point_num*3);
                p += point_num*3;
            }
            else {
                for (int i=0; i<point_num; i++) { // 耗时过长可优化
                    memcpy(&target[img_i][row_bais + col_bias + i*3], &bg[0], 3);
                }
            }
            col += point_num;
            p++;
        }

        if (FLAG == 1) { // 每行末尾补0
            int pad = (p-p_row_start) % 8;
            if (pad != 0) {
                p += 8 - pad;
            }
        }
        row++;
    }

    return;
}
