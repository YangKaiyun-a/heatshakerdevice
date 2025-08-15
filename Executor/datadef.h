#ifndef DATADEF_H
#define DATADEF_H


namespace GLOBAL_ENUM
{
    //执行执行结果
    enum Execute_Result
    {
        ERROR = -1,                 ///< 执行失败
        SUCCESS = 0,                ///< 执行成功
        CAN_DISCONNECTED,           ///< can通信未连接
        BUSY,                       ///< 设备忙（正在执行上条指令）
        PARSE_DATA_FAILED,          ///< 解析数据失败
        CANNOT_HEATING,             ///< 该模块不具备加热功能
        UNINIT,                     ///< 设备未初始化
        HEAT_INSTABLITY,            ///< 处于加热变化状态中
        SHAKE_STABLITY              ///< 处于振荡稳定状态中
    };

    //模块当前状态
    enum Module_Status
    {
        UNKNOWN = 0,                ///< 未初始化
        START,                      ///< 已开始加热/已开始振荡
        KEEP,                       ///< 已达到目标温度
        STOP                        ///< 已停止加热/已停止振荡
    };

}





#endif // DATADEF_H
