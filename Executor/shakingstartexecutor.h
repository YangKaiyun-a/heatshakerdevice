#ifndef SHAKINGSTARTEXECUTOR_H
#define SHAKINGSTARTEXECUTOR_H

#include "executorwrapper.h"

class ShakingStartExecutor : public ExecutorWrapper
{
public:
    explicit ShakingStartExecutor(int can_id, const QString &action);

    GLOBAL_ENUM::Execute_Result run(float param) override;

private:
    int writeTargetSpeed(float param);      ///< 写入目标转速
    int getShakingStatus(int32_t &status);  ///< 获取振荡状态
    int getHeatingStatus(int32_t &status);  ///< 获取加热状态
};

#endif // SHAKINGSTARTEXECUTOR_H
