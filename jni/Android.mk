# Copyright (c) 2017-2021 Qualcomm Technologies, Inc.
# All Rights Reserved.
# Confidential and Proprietary - Qualcomm Technologies, Inc.

LOCAL_PATH := $(call my-dir)

SVN_VERSION := $(shell ./getSvnVersion.sh)
ifeq ($(SVN_VERSION),)
   SVN_VERSION := 10000
   $(info [WARNING] Not found SVN Revision)
else
   $(info SVN_VERSION: $(SVN_VERSION))
endif 

ifeq ($(TARGET_ARCH_ABI), arm64-v8a)
   ifeq ($(APP_STL), c++_shared)
      SNPE_LIB_DIR :=./aarch64-android-clang8.0
   else
      $(error Unsupported APP_STL: '$(APP_STL)')
   endif
else ifeq ($(TARGET_ARCH_ABI), armeabi-v7a)
   ifeq ($(APP_STL), c++_shared)
      SNPE_LIB_DIR :=./arm-android-clang8.0
   else
      $(error Unsupported APP_STL: '$(APP_STL)')
   endif
else
   $(error Unsupported TARGET_ARCH_ABI: '$(TARGET_ARCH_ABI)')
endif
QTPATH := /opt/Android_QtLib
AIPATH:=../ai_quectel/
SNPE_INCLUDE_DIR :=../ai_quectel/zdl

include $(CLEAR_VARS)
LOCAL_MODULE := MyAIAnalyze
LOCAL_SRC_FILES := ../main.cpp ../mybuffer.cpp ../myflow.cpp ../myparams.cpp ../myprocess.cpp ../myusbthread.cpp ../master.cpp ../myanalysis.cpp ../myoperate.cpp ../myudpthread.cpp ../mythread.cpp ../3rdparty/qjson/qjson.cpp
#LOCAL_SRC_FILES += ../ai_quectel/AI_base.cpp ../ai_quectel/detect.cpp ../ai_quectel/Util.cpp ../ai_quectel/MySNPE.cpp ../ai_quectel/CreateUserBuffer.cpp

LOCAL_SRC_FILES += $(AIPATH)/zdl/CreateUserBuffer.cpp $(AIPATH)/zdl/SnpeUtils.cpp
LOCAL_SRC_FILES += $(AIPATH)/AIAgent.cpp $(AIPATH)/AI/DL/AIBase.cpp $(AIPATH)/AI/DL/MyUtils.cpp
LOCAL_SRC_FILES += $(AIPATH)/AI/DL/Detection/Detection.cpp $(AIPATH)/AI/DL/Detection/Detect_Quan.cpp $(AIPATH)/AI/DL/Detection/Detect_Quan_9out.cpp 
LOCAL_SRC_FILES += $(AIPATH)/AI/DL/Segmentation/Segmentation.cpp  $(AIPATH)/AI/DL/Segmentation/Seg_Reg.cpp $(AIPATH)/AI/DL/Segmentation/Seg_Quan.cpp $(AIPATH)/AI/DL/Segmentation/Reg.cpp
LOCAL_SRC_FILES += $(AIPATH)/AI/DL/InstanceSeg/InstanceSeg.cpp 
LOCAL_SRC_FILES += $(AIPATH)/AI/DL/Classification/Classification.cpp
LOCAL_SRC_FILES += $(AIPATH)/AI/DL/CustomModel/Kuihua_xstx.cpp
LOCAL_SRC_FILES += $(AIPATH)/AI/CustomProcess/doCustomProcess.cpp $(AIPATH)/AI/CustomProcess/dami_cp.cpp $(AIPATH)/AI/CustomProcess/zaliang_cp.cpp $(AIPATH)/AI/CustomProcess/chaguo_cp.cpp $(AIPATH)/AI/CustomProcess/myfv_cp.cpp
LOCAL_SRC_FILES += $(AIPATH)/inf/mFVKB_utils.cpp $(AIPATH)/inf/mFVKB_bottle.cpp
LOCAL_SRC_FILES += $(AIPATH)/ScreenCustom/common.cpp $(AIPATH)/ScreenCustom/dami.cpp
LOCAL_SRC_FILES += $(AIPATH)/ScreenCustom/myfva2.cpp $(AIPATH)/ScreenCustom/myfvb1cm.cpp
LOCAL_SRC_FILES += $(AIPATH)/ScreenCustom/chaguo.cpp $(AIPATH)/ScreenCustom/ScreenCustom.cpp

LOCAL_SRC_FILES += ../build/moc/moc_master.cpp ../build/moc/moc_myanalysis.cpp ../build/moc/moc_mybuffer.cpp ../build/moc/moc_myoperate.cpp ../build/moc/moc_myprocess.cpp ../build/moc/moc_myudpthread.cpp ../build/moc/moc_myusbthread.cpp ../build/moc/moc_mythread.cpp

LOCAL_NDK_STL_VARIANT := c++_static
LOCAL_CFLAGS := -DENABLE_GL_BUFFER -DMY_SVN=$(SVN_VERSION) -DPRODUCT_CROP
LOCAL_C_INCLUDES +=$(AIPATH)/zdl
LOCAL_C_INCLUDES +=../3rdparty
LOCAL_C_INCLUDES +=../ai ../ai_bt ../ai_rk ../ai_quectel
LOCAL_C_INCLUDES +=../ai ../ai_bt ../ai_rk ../ai_rk/opencv2 ../ai_rk/opencv2/core  ../ai_quectel
LOCAL_C_INCLUDES +=$(QTPATH)/include
LOCAL_C_INCLUDES +=$(QTPATH)/include/QtCore $(QTPATH)/include/QtCore/5.9.7
LOCAL_C_INCLUDES +=$(QTPATH)/include/QtGui $(QTPATH)/include/QtGui/5.9.7 $(QTPATH)/include/QtNetwork
LOCAL_C_INCLUDES +=../libs/libusb/include ../libs/decrypt/include

LOCAL_LDFLAGS += -pie -fPIE -L./ -L./aarch64-android-clang8.0/
LOCAL_LDFLAGS += -L$(QTPATH)/lib/ -L../libs/libusb -L../libs/decrypt
LOCAL_LDLIBS     := -lSNPE -lGLESv2 -lEGL -lgxiapi -lopencv_java4 -lyolov5 -lusb -lQt5Core -lQt5Gui -lQt5Network -lopt
include $(BUILD_EXECUTABLE)


