#!/bin/sh

# define
APP=MyAISorter2
APP_DIR=/home/linaro/app
BACKUPS_DIR=/home/linaro/backups

# set local network
sudo ifconfig eth0 down
sudo ifconfig eth0 hw ether 8C:8C:AA:75:DB:2C
sudo ifconfig eth0 up
sudo ifconfig eth0 192.168.1.2

# stop network service
sudo systemctl stop systemd-networkd
sudo systemctl stop systemd-timesyncd
sudo systemctl stop systemd-resolved
sudo killall wpa_supplicant
sudo killall irqbalance
sudo killall docker-containerd
sudo killall dockerd
sudo rm -rf /var/log/*

# set remote network
sudo arp -s 192.168.1.1 00:1c:18:3a:4a:cb

# delete backups
find $BACKUPS_DIR -mtime +2 -exec rm -rf {} \;

# start app
while [ 1 ]
do
    STAT=`ps -aux | grep $APP | grep -v "grep"`
    if [ -z "$STAT" ]; then
	cd $APP_DIR
	./$APP
    fi
    sleep 1
done
