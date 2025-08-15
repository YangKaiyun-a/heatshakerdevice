#ifndef HEATINGSTARTEXECUTOR_H
#define HEATINGSTARTEXECUTOR_H

#include "executorwrapper.h"
#include "datadef.h"


class HeatingStartExecutor : public ExecutorWrapper
{
public:
    explicit HeatingStartExecutor(int can_id, const QString &action);

    GLOBAL_ENUM::Execute_Result run(float param) override;

private:
    int writeTargetTemperature(float param);
    int getHeatingStatus(int32_t &status);
};

#endif // HEATINGSTARTEXECUTOR_H
