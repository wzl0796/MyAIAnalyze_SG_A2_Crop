#!/bin/sh

MOUNT_DIR=""
HOME=/home/linaro
APP_DIR=$HOME/app
CNF_DIR=$HOME/cnf
IMG_DIR=$HOME/images
BACKUPS_DIR=$HOME/backups
DATE=`date +%Y%m%d%H%M%S`

usage()
{
	echo "--------------------------------------------------"
	echo ""
	echo "do_action.sh <action>"
	echo ""
	echo "***** action *****"
	echo "upgrade_app: Upgrade application from u-disk"
	echo "upgrade_model: Upgrade model from u-disk"
	echo "export_image: Export image to u-disk"
	echo "export_log: Export log file to u-disk"
	echo "loopup_file: Lookup model file or application of u-disk"
	echo "upgrade_model_local: Upgrade model from local"
    echo "copy_file: copy file"
	echo ""
	echo "--------------------------------------------------"
}

get_mount_dir()
{
	DEVICE_INFO=`cat /proc/partitions | grep sd | tail -n 1`
	if [ -z "$DEVICE_INFO" ]; then
		echo "Error: udisk not found!"
		exit 2
	fi
	
	DEVICE=`echo $DEVICE_INFO | cut -d " " -f 4`
	MOUNT_DIR=`mount | grep $DEVICE | head -n 1 | cut -d " " -f 3`
	if [ -z "$MOUNT_DIR" ]; then
		MOUNT_DIR=/media/udisk
		sudo mkdir -p $MOUNT_DIR
		sudo mount /dev/$DEVICE $MOUNT_DIR
		if [ $? -ne 0 ]; then
			echo "Error: udisk not found!"
			exit 2
		fi
	fi
}

if [ $# -ne 3 ]
then
	usage
	exit 1
fi

case "$1" in
	"upgrade_app")
		get_mount_dir
		if [ ! -e "$MOUNT_DIR/$2" ]; then
			echo "Error: file not found!"
			exit 3
		fi
		SIZE=`ls -lh $MOUNT_DIR/$2 | awk '{print $5}'`
		if [ "$SIZE" != "32M" ]; then
			echo "Error: file is uncorrect!"
			exit 4
		fi
                sudo rm -f $HOME/meryer.bin.bak
                sudo mv $HOME/meyer.bin $HOME/meyer.bin.bak
                sudo cp -f $MOUNT_DIR/$2 $HOME/meyer.bin

		if [ $? -ne 0 ]; then
			echo "Error: file copy failed!"
                        sudo mv $HOME/meyer.bin.bak $HOME/meyer.bin
			exit 4
		fi
		break;;
        "copy_file")
                get_mount_dir
                if [ ! -e "$MOUNT_DIR/$2" ]; then
                        echo "Error: file not found!"
                        exit 3
                fi
                sudo cp -f $MOUNT_DIR/$2 $HOME/meyer.rpd
                if [ $? -ne 0 ]; then
                        echo "Error: file copy failed!"
                        exit 4
                fi
                break;;
	"upgrade_model")
		get_mount_dir
		if [ ! -e "$MOUNT_DIR/$2" ]; then
			echo "Error: file not found! $MOUNT_DIR/$2"
			exit 3
		fi

		if [ ! -e "$3" ]; then
                        sudo mkdir -p $3
		fi

                sudo rm -rf $3_bak
                sudo mv $3 $3_bak
                sudo mkdir -p $3
		sudo unzip -j $MOUNT_DIR/$2 -d $3
		if [ $? -ne 0 ]; then
			echo "Error: file copy failed!"
			exit 4
		fi
		break;;

	"export_image")
		get_mount_dir
		if [ "`ls $IMG_DIR`" = "" ]; then
			echo "Error: directory is empty!"
			exit 3
		fi
                #sudo mkdir -p $BACKUPS_DIR
                #sudo zip -rj $BACKUPS_DIR/$DATE.zip $IMG_DIR
		#if [ $? -ne 0 ]; then
		#	echo "Error: file compress failed!"
		#	exit 4
		#fi
		#sudo cp $BACKUPS_DIR/$DATE.zip $MOUNT_DIR
	        sudo cp $HOME/images.zip $MOUNT_DIR
		if [ $? -ne 0 ]; then
			echo "Error: file copy failed!"
			exit 4
		fi
		sudo rm -f $IMG_DIR/*.png
		break;;

	"export_log")
		get_mount_dir
		if [ ! -e "$CNF_DIR/log.txt" ]; then
			echo "Error: file not found!"
			exit 3
		fi
		sudo cp $CNF_DIR/log.txt $MOUNT_DIR/${DATE}_log.txt
		if [ $? -ne 0 ]; then
			echo "Error: file copy failed!"
			exit 4
		fi
		break;;

	"lookup_file")
		get_mount_dir
		if [ "$2" = "0" ]; then
                        echo `ls $MOUNT_DIR |grep '^mBS.*BM.*\.bin$'` > $CNF_DIR/filelist
		fi
		if [ "$2" = "1" ]; then
			echo `ls $MOUNT_DIR |grep '^[A-Za-z].*\.zip$'` > $CNF_DIR/filelist
		fi
                if [ "$2" = "2" ]; then
                        echo `ls $MOUNT_DIR |grep '^[A-Za-z].*\.rpd$'` > $CNF_DIR/filelist
                fi
		break;;

        "upgrade_model_local")
                sudo rm -rf $CNF_DIR/Model$2
                sudo unzip -j $HOME/meyer.zip -d $CNF_DIR/Model$2
                sudo rm -f $HOME/meyer.zip
                if [ $? -ne 0 ]; then
                     echo "Error: upgrade model from local failed!"
                     exit 1
                fi
		break;;

	*)
		usage
		exit 1
esac

sudo sync
sudo umount $MOUNT_DIR
echo "Finished!"
exit 0

