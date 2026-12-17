#!/bin/sh

# define
APP_BIN=meyer.bin
SOC=sg
APP_DIR=../libs/arm64-v8a/
APP_COUNT=1024
APP_VER=1.02

# usage
print_usage()
{
    echo ""
    echo "Usage: package sg software"
    echo "PLATFORM: SG560D soc"
    echo "Examples:"
    echo "./packagesBin.sh # default V1.01.bin"
    echo ""
}

APP_BIN=mFV_SDXX_SG_V$APP_VER.bin

# make ext4 disk
    dd if=/dev/zero of=$APP_BIN bs=1k count=$APP_COUNT
    sudo mkfs.ext4 $APP_BIN
    sudo mkdir app_bak/
    sudo mount $APP_BIN app_bak/
    sudo cp -rf $APP_DIR/MyAIAnalyze  app_bak/
    sudo cp -rf ./env.sh app_bak/
    sudo find app_bak/ -name .svn -print | xargs rm -rf
    sudo umount app_bak/
    rm -rf app_bak/

