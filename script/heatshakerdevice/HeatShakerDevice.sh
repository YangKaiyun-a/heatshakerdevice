#!/bin/sh

 # 获取脚本名称
appname=`basename $0 | sed s,\.sh$,,`
 
 # 获取脚本目录路径
dirname=`dirname $0`
 
 # 获取到脚本的绝对路径
tmp="${dirname#?}"
if [ "${dirname%$tmp}" != "/" ]; then
    dirname=$PWD/$dirname
fi
 
 # 动态库路径
export LD_LIBRARY_PATH=$dirname/lib:$LD_LIBRARY_PATH

 # Qt插件路径
export QT_PLUGIN_PATH=$dirname/lib/plugins
 
$dirname/$appname "$@"
 
