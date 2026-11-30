#QT -= gui
QT += network
QT += gui-private

CONFIG += c++11 console
CONFIG -= app_bundle

MOC_DIR = build/moc
OBJECTS_DIR = build/obj
RCC_DIR = build/rcc

# The following define makes your compiler emit warnings if you use
# any feature of Qt which as been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += main.cpp \
    mybuffer.cpp \
    myflow.cpp \
    myoperate.cpp \
    myparams.cpp \
    myprocess.cpp \
    myudpthread.cpp \
    myusbthread.cpp \
    master.cpp \
    mythread.cpp \
    myanalysis.cpp \
    #ai_quectel/detect.cpp \
    ai_quectel/zdl/CreateUserBuffer.cpp \
    ai_quectel/zdl/SnpeUtils.cpp \
    ai_quectel/AI/CustomProcess/dami_cp.cpp \
    ai_quectel/AI/CustomProcess/doCustomProcess.cpp \
    ai_quectel/AI/CustomProcess/zaliang_cp.cpp \
    ai_quectel/AI/CustomProcess/dami_cp.cpp \
    ai_quectel/AI/CustomProcess/doCustomProcess.cpp \
    ai_quectel/AI/CustomProcess/zaliang_cp.cpp \
    ai_quectel/AI/DL/AIBase.cpp \
    ai_quectel/AI/DL/MyUtils.cpp \
    ai_quectel/AI/DL/Detection/Detection.cpp \
    ai_quectel/AI/DL/Detection/Detect_Quan.cpp \
    ai_quectel/AI/DL/Detection/Detect_Quan_9out.cpp \
    ai_quectel/AI/DL/Segmentation/Segmentation.cpp \
    ai_quectel/AI/DL/Segmentation/Seg_Quan.cpp \
    ai_quectel/AI/DL/Segmentation/Seg_Reg.cpp \
    ai_quectel/ScreenCustom/chaguo.cpp \
    ai_quectel/ScreenCustom/common.cpp \
    ai_quectel/ScreenCustom/dami.cpp \
    ai_quectel/ScreenCustom/ScreenCustom.cpp \
    3rdparty/qjson/qjson.cpp \
    ai_quectel/ScreenCustom/myfva2.cpp \
    ai_quectel/ScreenCustom/myfvb1cm.cpp \
    ai_quectel/AI/CustomProcess/myfv_cp.cpp \
    ai_quectel/AI/DL/Classification/Classification.cpp

HEADERS += \
    mybuffer.h \
    myflow.h \
    myoperate.h \
    myparams.h \
    myprocess.h \
    myudpthread.h \
    myusbthread.h \
    master.h \
    mythread.h \
    myanalysis.h \
    ai_bt/bmutility.h \
    ai_bt/bmutility_image.h \
    #ai_quectel/detect.h \
    ai_quectel/zdl/CreateUserBuffer.hpp \
    ai_quectel/zdl/SnpeUtils.hpp \
    ai_quectel/AI/CustomProcess/dami_cp.h \
    ai_quectel/AI/CustomProcess/doCustomProcess.h \
    ai_quectel/AI/CustomProcess/zaliang_cp.h \
    ai_quectel/AI/CustomProcess/dami_cp.h \
    ai_quectel/AI/CustomProcess/doCustomProcess.h \
    ai_quectel/AI/CustomProcess/zaliang_cp.h \
    ai_quectel/AI/DL/AIBase.h \
    ai_quectel/AI/DL/MyUtils.h \
    ai_quectel/AI/DL/Detection/Detection.h \
    ai_quectel/AI/DL/Detection/Detect_Quan.h \
    ai_quectel/AI/DL/Detection/Detect_Quan_9out.h \
    ai_quectel/AI/DL/Segmentation/Segmentation.h \
    ai_quectel/AI/DL/Segmentation/Seg_Quan.h \
    ai_quectel/AI/DL/Segmentation/Seg_Reg.h \
    ai_quectel/ScreenCustom/chaguo.h \
    ai_quectel/ScreenCustom/common.h \
    ai_quectel/ScreenCustom/dami.h \
    ai_quectel/ScreenCustom/ScreenCustom.h \
    3rdparty/qjson/qjson.h \
    ai_quectel/ScreenCustom/myfva2.h \
    ai_quectel/ScreenCustom/myfvb1cm.h \
    ai_quectel/AI/CustomProcess/myfv_cp.h \
    ai_quectel/AI/DL/Classification/Classification.h \
    3rdparty/nlohmann/json.hpp \
    3rdparty/nlohmann/json_fwd.hpp

# nlohmann json
INCLUDEPATH += $$PWD/3rdparty \
               $$PWD/3rdparty/nlohmann

unix {
    DEFINES += MY_SVN=$$[SVN_VERSION]
#    DEFINES += MY_APPVER=\"\\\"$$[APP_VERSION]\\\"\"

    DEFINES += MY_PRODUCT=$$[PRODUCT_TYPE]
    if (contains(DEFINES, MY_PRODUCT=crop)) {
        DEFINES += PRODUCT_CROP
    }


    # define soc platform
    DEFINES += MYPLAFORM=$$[PLATFORM]
    if (contains(DEFINES, MYPLAFORM=nv)) {
        DEFINES += NVIDIA
        DESTDIR = app/
        HEADERS += ai/class_detector.h
        LIBS += -Lapp/ -ldetector
        INCLUDEPATH += /usr/include/opencv4
    }

    if (contains(DEFINES, MYPLAFORM=bt)) {
        DEFINES += BITMAIN
        DESTDIR = app_bt/
        HEADERS += ai_bt/*.hpp
        HEADERS += jni/zdl/
        SOURCES += ai_bt/*.cpp
        INCLUDEPATH += /usr/include/bmruntime \
                   /usr/include/bmlib \
                   /usr/include/ffmpeg
        LIBS += -L/system/lib -lbmrt -lbmlib -lbmcv
    }

    if (contains(DEFINES, MYPLAFORM=rk)) {
        DEFINES += ROCKCHIP
        DESTDIR = app_rk/
        HEADERS += ai_rk/*.h
        SOURCES += ai_rk/*.cpp
        INCLUDEPATH += ai_rk/
        LIBS += -Lai_rk/lib -lopencv_videoio -ltiff -ljasper -lrknn_runtime
        LIBS += -Lai_rk/lib/decrypt/lib -ldecrypt
    }
    
    if (contains(DEFINES, MYPLAFORM=sg)) {
        DEFINES += QUECTEL
        DESTDIR = app_quectel/
        HEADERS += ai_quectel/*.h \
                   ai_quectel/inf/*.h
        SOURCES += ai_quectel/*.cpp \
                   ai_quectel/inf/*.cpp
        INCLUDEPATH += ai_quectel/ ai_quectel/zdl/ ai_quectel/inf/
        INCLUDEPATH += jni/zdl/
        LIBS += -Lai_quectel/zdl -lopencv_videoio -ltiff -ljasper -lrknn_runtime
        LIBS += -Lai_rk/lib/decrypt/lib -ldecrypt
        LIBS += -Ljni/aarch64-android-clang8.0 -lyolov5
    }

    LIBS += -lopencv_core -lopencv_imgproc -lopencv_dnn -lopencv_highgui -lopencv_imgcodecs
}

win32: LIBS += -lWs2_32
