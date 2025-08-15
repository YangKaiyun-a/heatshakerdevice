#include "executorfactory.h"
#include "../DataHandler/datahandler.h"
#include "heatingstartexecutor.h"
#include "heatingstoptexecutor.h"
#include "shakingstartexecutor.h"
#include "shakingstopexecutor.h"
#include "initexecutor.h"
#include "temperatures.h"


std::shared_ptr<ExecutorWrapper> ExecutorFactory::CreateExecutorWrapper(int can_id, const QString& action)
{
    if (can_id < 0)
    {
        return nullptr;
    }

    if (action == "init")
    {
        //复位
        return std::make_shared<InitExecutor>(can_id, action);
    }
    else if (action == "heating_start")
    {
        //开启加热
        return std::make_shared<HeatingStartExecutor>(can_id, action);
    }
    else if (action == "heating_stop")
    {
        //停止加热
        return std::make_shared<HeatingStoptExecutor>(can_id, action);
    }
    else if (action == "shaking_start")
    {
        //开启振荡
        return std::make_shared<ShakingStartExecutor>(can_id, action);
    }
    else if (action == "shaking_stop")
    {
        //停止振荡
        return std::make_shared<ShakingStopExecutor>(can_id, action);
    }
    else if (action == "get_status")
    {
        //获取温度
        return std::make_shared<Temperatures>(can_id, action);
    }


    return nullptr;
}
