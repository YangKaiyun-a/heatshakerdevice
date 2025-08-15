#include "acturator.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "eds_master.h"

#ifdef __cplusplus
}
#endif

#include <QDebug>

QMutex Actuator::m_mutex;

static QSemaphore sem_memW(0);  // QSemaphore 初始化，值为 0
static QSemaphore sem_memR(0);

QSemaphore* Actuator::semW = nullptr;
QSemaphore* Actuator::semR = nullptr;


static void call_backW(CO_Data* d, UNS8 nodeid)
{
    sem_memW.release();
}
static void call_backR(CO_Data* d, UNS8 nodeid)
{
    sem_memR.release();
}

//实际写SDO接口
static int write_sdo(int can_id, int index, int subindex, int type, void* value, int size)
{
    EnterMutex();

    if (writeNetworkDictCallBack(&eds_master_Data, can_id, index, subindex, size, type, value, call_backW, 0) == 0)
    {
        LeaveMutex();
        sem_memW.acquire();
    }
    else
    {
        LeaveMutex();
    }

    UNS32 abortCode;
    UNS8 ret = getWriteResultNetworkDict(&eds_master_Data, can_id, &abortCode);
    closeSDOtransfer(&eds_master_Data, can_id, SDO_CLIENT);

    if (ret != SDO_FINISHED)
    {
        qDebug() << "Write SDO Failed " \
                 << "can id: " << QString::number(can_id, 16) \
                 << "index: " << QString::number(index, 16) \
                 << "subindex: " << QString::number(subindex, 16) \
                 << "ret: " << QString::number(ret, 16);

        return -EFAULT;
    }
    return ret == SDO_FINISHED ? 0 : -1;
}

//实际读SDO的接口
static int read_sdo(int can_id, int index, int sub_index, int type, int size, void* data)
{
    EnterMutex();

    if(readNetworkDictCallback(&eds_master_Data, can_id, index, sub_index, type, call_backR, 0) == 0)
    {
        LeaveMutex();
        sem_memR.acquire();
    }
    else
    {
        LeaveMutex();
    }

    UNS32 abortCode;
    UNS32 read_size = size;
    UNS8 ret = getReadResultNetworkDict(&eds_master_Data, can_id, data, &read_size, &abortCode);

    if (ret != SDO_FINISHED)
    {
        qDebug() << "Read SDO Failed " \
                 << "can id: " << can_id \
                 << "index: " << QString::number(index, 16) \
                 << "subindex: " << QString::number(sub_index, 16) \
                 << "ret: " << QString::number(ret, 16);

        return -EFAULT;
    }

    return ret == SDO_FINISHED ? 0 : -1;
}

//对外提供的SDO接口
int Actuator::writeSDO(int index, int subindex, int type, void* value, int size)
{
    QMutexLocker lock(&m_mutex);

    if (Actuator::semW == nullptr)
    {
        Actuator::semW = &sem_memW;
    }

    return write_sdo(this->can_id, index, subindex, type, value, size);
}

int Actuator::setRunning()
{
    int32_t value = 1;
    return this->writeSDO(this->index, 0x01, uint32, &value, sizeof(value));
}

int Actuator::setArgs(const std::vector<std::shared_ptr<args_item>>& args_list)
{
    int ret = 0;
    for(auto& item : args_list)
    {
        if(this->writeSDO(item->index, item->sub_index, item->get_data_type(), item->data(), item->size()) != 0)
        {
            ret = -EFAULT;
            break;
        }
    }

    return ret;
}

int Actuator::readSDO(int index, int sub_index, int type, int size, void* data)
{
    QMutexLocker lock(&m_mutex);

    if (Actuator::semR == nullptr)
    {
        Actuator::semR = &sem_memR;
    }

    return read_sdo(this->can_id, index, sub_index, type, size, data);
}


