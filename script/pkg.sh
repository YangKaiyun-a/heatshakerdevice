PACKINGPATH=/tmp/heatshakerdevice_installfiles		# 打包文件路径
BUILDPATH=./build					# 临时构建路径
PROJECTPATH=./heatshakerdevice				# 项目文件夹
LIBRARY=./lib						# lib库路径
OUTPUT=heatshakerdevice-$(shell git rev-parse HEAD).sh	# sh压缩包名称
OPENSLL_ZIP=./openssl-3.0.2.tar.gz			# openssl压缩包

# 构建文件夹
#heatshakerdevice
#├── lib
#│   ├── plugin
#│   │   └── tls
#│   │	      ├── libqcertonlybackend.so
#│   │	      ├── libqopensslbackend.so
#│   │	      ├── qcertonlybackend.debug
#│   │	      └── qopensslbackend.debug
#│   └── *.so
#│       
#├── device_config.json
#├── HeatShakerDevice
#└── HeatShakerDevice.sh


if [ -d ${PACKINGPATH} ]; then 
    rm -r ${PACKINGPATH}
fi

mkdir -p ${PACKINGPATH} 		# 构建 /tmp/heatshakerdevice_installfiles
cp -r ${PROJECTPATH} ${PACKINGPATH}	# 构建 /tmp/heatshakerdevice_installfiles/heatshakerdevice
cp install.sh ${PACKINGPATH}		# 构建 /tmp/heatshakerdevice_installfiles/install.sh
cp ${OPENSLL_ZIP} ${PACKINGPATH}		# 构建 /tmp/heatshakerdevice_installfiles/openssl-3.0.2.tar.gz

OUTPUT=heatshakerdevice--$(git rev-parse HEAD).sh
./makeself/makeself.sh ${PACKINGPATH} ${OUTPUT} "heatshakerdevice packages" ./install.sh
chmod a+x ${OUTPUT}
echo "生成的安装包: ${OUTPUT}"



rm -rf ${BUILDPATH}
	

	
