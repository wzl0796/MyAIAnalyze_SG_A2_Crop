#!/bin/sh

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 1
cd "$SCRIPT_DIR" || exit 1

# define
SOC=nv
APP_DIR=app
APP_BIN=meyer.bin
QMAKE=qmake
APP_VER="1.00"
APP_COUNT=32768

# usage
print_usage()
{
    echo ""
    echo "Usage: qtbuild.sh <PLATFORM...> [TYPE...]"
    echo "PLATFORM: nv-nvidia soc, bt-bitmain soc, rk-rockchip soc"
    echo "TYPE: release-build and generate meyer.bin"
    echo ""
    echo "Examples:"
    echo "./qtbuild.sh nv release	# build mBS_SDXX_NV.bin for nvidia soc"
    echo "./qtbuild.sh bt release	# build mBS_SDXX_BT.bin for bitmain soc"
    echo "./qtbuild.sh rk release	# build mBS_SDXX_RK.bin for rockchip soc"
    echo "./qtbuild.sh nv		# just build application for nvidia soc"
    echo "./qtbuild.sh sg		# just build application for SG560D soc"
    echo ""
}

# check parameters
if [ $# -gt 2 ]; then
    print_usage
    exit 1
fi

case "$1" in
    "nv")
    SOC=nv
    APP_DIR=app
    APP_VER="1.02"
    APP_BIN=mBS_SDXX_NV_V$APP_VER.bin
    break;;
    
    "bt")
    SOC=bt
    APP_DIR=app_bt
    APP_VER="1.05"
    APP_BIN=mBS_SDXX_BM_V$APP_VER.bin
    export PATH=$PATH:/usr/lib/qt5/bin
    break;;

    "rk")
    SOC=rk
    APP_DIR=app_rk
    QMAKE=/home/zlgmcu/work/rk1808_linux_sdk_v1.1.7/buildroot/output/rockchip_rk1808/build/qt5base-5.12.2/bin/qmake
    APP_VER="1.02"
    APP_BIN=mBS_SDXX_RK_V$APP_VER.bin
    APP_COUNT=8192
    break;;

    "sg")
    SOC=sg
    APP_DIR=app_quectel
    #QMAKE=/home/zlgmcu/work/rk1808_linux_sdk_v1.1.7/buildroot/output/rockchip_rk1808/build/qt5base-5.12.2/bin/qmake
    TOOLCHAIN=/opt/aarch64-rockchip-linux-gnu/bin
    PATH=$TOOLCHAIN:$PATH
    QMAKE=/opt/Qt5.9.9-IPC3568/bin/qmake
    APP_VER="1.01"
    APP_BIN=mFV_SDXX_sg_V$APP_VER.bin
    APP_COUNT=8192
    break;;

    *)
    print_usage
    exit 1;;
esac

# svn version
MYSVN=`svn info | awk 'BEGIN{FS=": "} $1=="Revision" || $1=="�汾" {print $2}'`
if [ "$MYSVN" = "" ]; then
    MYSVN=10000
fi
$QMAKE -set SVN_VERSION $MYSVN
$QMAKE -set PLATFORM $SOC
$QMAKE -set APP_VERSION $APP_VER

# qmake & make
if ! "$QMAKE" "$SCRIPT_DIR/MyAIAnalyze.pro"; then
    echo "Error: qmake failed!"
    exit 1
fi
make -j4
if [ $? -ne 0 ]; then
    echo "Error: Compile faield!"
    exit 1
fi

# build release
if [ "$2" = "release" ]; then
    # make ext4 disk
    dd if=/dev/zero of=$APP_BIN bs=1k count=$APP_COUNT
    sudo mkfs.ext4 $APP_BIN
    sudo mkdir app_bak/
    sudo mount $APP_BIN app_bak/
    sudo cp -rf $APP_DIR/* app_bak/
    sudo find app_bak/ -name .svn -print | xargs rm -rf
    sudo umount app_bak/
    rm -rf app_bak/
fi

