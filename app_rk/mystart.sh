#!/bin/sh

# define
APP=MyAISorter2
APP_DIR=/userdata/app

# set local mac&ip
ifconfig eth0 down
ifconfig eth0 hw ether 8c:8c:aa:75:db:2c
ifconfig eth0 -arp
sleep 10
ifconfig eth0 up
ifconfig eth0 192.168.1.2

# set arp list
arp -s 192.168.1.1 00:1c:18:3a:4a:cb

export LD_LIBRARY_PATH=./:$LD_LIBRARY_PATH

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

