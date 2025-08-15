#!/bin/bash

# 安装目录路径
PROJECTPATH="heatshakerdevice"					# 项目文件名称 heatshakerdevice
INSTALL_DIR="/opt/${PROJECTPATH}"				# 项目文件的绝对路径 /opt/heatshakerdevice
SERVICE_NAME="${PROJECTPATH}.service"				# 服务名称 heatshakerdevice.service
SERVICE_FILE_PATH=${INSTALL_DIR}/service/${SERVICE_NAME}	# 服务位于项目中的路径 heatshakerdevice/service/heatshakerdevice.service
OPENSSL_ZIP="openssl-3.0.2.tar.gz"				# openssl压缩包名称



echo "检查 heatshakerdevice 服务..."
if systemctl is-active --quiet ${SERVICE_NAME}; then
    echo "服务已运行，停止服务..."
    sudo systemctl stop ${SERVICE_NAME}
    echo "服务已停止"
else
    echo "服务没有运行"
fi






echo "检查当前系统的 OpenSSL 版本..."
openssl_version=$(openssl version | awk '{print $2}')
required_version="3"

# 获取 OpenSSL 主版本号（从版本号字符串中提取第一位数字）
version_major=$(echo $openssl_version | cut -d'.' -f1)

# 判断是否为 OpenSSL 3.x
if [ "$version_major" != "$required_version" ]; then
    echo "当前 OpenSSL 版本为 $openssl_version, 不是 OpenSSL 3.x，开始安装 OpenSSL 3.x"
    
    # 安装编译包
    echo "安装编译工具..."
    sudo apt update
    sudo apt install -y g++ make perl

    # 解压源代码压缩包
    echo "解压 ${OPENSSL_ZIP}..."
    tar -zxf $OPENSSL_ZIP

    # 切换到解压后的源代码目录
    cd openssl-3.0.2/

    # 配置编译项
    echo "配置 OpenSSL 3.x 编译项..."
    sudo ./config --prefix=/usr/local/openssl

    # 编译，-j32是用32线程编译，速度更快
    echo "开始编译 OpenSSL 3.x..."
    sudo make -j32

    # 安装 OpenSSL
    echo "安装 OpenSSL 3.x..."
    sudo make install

    # 备份原来 openssl
    sudo mv /usr/bin/openssl /usr/bin/openssl.back

    # 创建软链接到系统位置
    sudo ln -s /usr/local/openssl/bin/openssl /usr/bin/openssl

    # 将 openssl 的库添加到系统
    echo "将 OpenSSL 库路径添加到系统..."
    if [ ! -f /etc/ld.so.conf.d/openssl.conf ]; then
        sudo touch /etc/ld.so.conf.d/openssl.conf
    fi
    
    echo '/usr/local/openssl/lib64' | sudo tee /etc/ld.so.conf.d/openssl.conf
    sudo ldconfig
    echo "OpenSSL 3.x 安装完成"
    cd ..
else
    echo "当前系统已经安装 OpenSSL 3.x，无需重新安装"
fi



# 解压 文件夹
echo "正在解压并安装 ${PROJECTPATH}..."

if [ ! -d "$INSTALL_DIR" ]; then
    echo "创建目录 $INSTALL_DIR"
    sudo mkdir -p "$INSTALL_DIR"
    
    # 全部复制到目标路径
    sudo cp -r ${PROJECTPATH}/* "$INSTALL_DIR/"
else
    # 删除所有文件，除了配置文件和日志
    echo "清空目标目录中的文件，保留 log 文件夹和 device_config.json 文件..."
    find "$INSTALL_DIR" -mindepth 1 -not -path "$INSTALL_DIR/log*" -not -name "device_config.json" -exec sudo rm -rf {} \;
    
    # 使用 rsync 复制源目录的文件到目标目录，排除 log 文件夹和 device_config.json 文件
    sudo rsync -av --exclude 'log/' --exclude 'device_config.json' ${PROJECTPATH}/ "$INSTALL_DIR/"

fi


# 设置执行权限
sudo chown -R $USER:$USER $INSTALL_DIR
sudo chmod +x -R $INSTALL_DIR

echo "设置开机自启动...."

# 将 systemd 服务文件复制到 /etc/systemd/system/ 目录
if [ -f ${SERVICE_FILE_PATH} ]; then
    sudo cp ${SERVICE_FILE_PATH} /etc/systemd/system/
    echo "服务文件已复制到 /etc/systemd/system/"
else
    echo "未找到服务文件 ${SERVICE_FILE_PATH}"
    exit 1
fi

sudo chmod 644 /etc/systemd/system/${SERVICE_NAME}

echo "重载 systemd 配置..."
sudo systemctl daemon-reload

echo "激活 heatshakerdevice 服务"
sudo systemctl enable heatshakerdevice.service

echo "启动 heatshakerdevice 服务"
sudo systemctl start heatshakerdevice.service

echo "安装成功！可退出对话框"

