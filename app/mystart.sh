#!/bin/sh

# define
APP=MyAISorter2
BACKUPS_DIR=/home/meyer/backups
AI_LIB=libdetector.so
LIB_PATH=/usr/lib/aarch64-linux-gnu

# copy library
diff $AI_LIB $LIB_PATH/$AI_LIB
if [ $? -ne 0 ]; then
	sudo cp $AI_LIB $LIB_PATH/$AI_LIB
fi

# set local network
sudo ifconfig eth0 down
sudo ifconfig eth0 hw ether 8C:8C:AA:75:DB:2C
sudo ifconfig eth0 up
sudo ifconfig eth0 192.168.1.2

# set remote network
sudo arp -s 192.168.1.1 00:1c:18:3a:4a:cb

# delete backups
find $BACKUPS_DIR -mtime +2 -exec rm -rf {} \;

# start app
while [ 1 ]
do
    STAT=`ps -aux | grep $APP | grep -v "grep"`
    if [ -z "$STAT" ]; then
	./$APP
    fi
    sleep 1
done
