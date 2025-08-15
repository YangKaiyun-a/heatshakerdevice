#pragma once

#include <QObject>

#include "executorwrapper.h"


// 创建一个单例工厂
class ExecutorFactory : public QObject
{
    Q_OBJECT
public:
    static ExecutorFactory& Instance()
    {
        static ExecutorFactory instance;
        return instance;
    }

  //创建一个ExecutorWrapper
  std::shared_ptr<ExecutorWrapper> CreateExecutorWrapper(int can_id, const QString& action);

private:
    ExecutorFactory() = default;
    ~ExecutorFactory() = default;
    ExecutorFactory(const ExecutorFactory&) = delete;
    ExecutorFactory& operator=(const ExecutorFactory&) = delete;

protected:

};
