echo 3 > /proc/sys/kernel/printk
chmod +x MyAISorter*
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/data/local/tmp/meyer_sg:/data/local/tmp/meyer_sg/Qtlib
export PATH=$PATH:/data/local/tmp/meyer_sg/bin
export ADSP_LIBRARY_PATH="/data/local/tmp/meyer_sg/dsp;/system/lib/rfsa/adsp;/system/vendor/lib/rfsa/adsp;/dsp"

#echo 1 > /sys/devices/system/cpu/cpu0/online
#echo 1 > /sys/devices/system/cpu/cpu1/online
#echo 1 > /sys/devices/system/cpu/cpu2/online
#echo 1 > /sys/devices/system/cpu/cpu3/online
#echo 1 > /sys/devices/system/cpu/cpu4/online
#echo 1 > /sys/devices/system/cpu/cpu5/online
echo 1 > /sys/devices/system/cpu/cpu6/online
#echo 1 > /sys/devices/system/cpu/cpu7/online

echo 1 > /sys/module/lpm_levels/parameters/sleep_disabled

#echo performance > /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor
#echo performance > /sys/devices/system/cpu/cpu1/cpufreq/scaling_governor
#echo performance > /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor
#echo performance > /sys/devices/system/cpu/cpu3/cpufreq/scaling_governor
#echo performance > /sys/devices/system/cpu/cpu4/cpufreq/scaling_governor
#echo performance > /sys/devices/system/cpu/cpu5/cpufreq/scaling_governor
echo performance > /sys/devices/system/cpu/cpu6/cpufreq/scaling_governor
#echo performance > /sys/devices/system/cpu/cpu7/cpufreq/scaling_governor

#echo Y > /sys/module/lpm_levels/parameters/sleep_disabled
