#include "il/scheduler.h"

namespace il{

    Scheduler::Scheduler(std::vector<ThreadId> order):order_(std::move(order)){

        if(!order_.empty()){
            current_ = order_[0];
            nextIndex_ = 1;
        }
    }

    void Scheduler::waitForTurn(ThreadId id){ // all threads will call this and only one will be running
        // rest will be asleep

        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock,[this,id] {return current_ == id;});

    }

    void Scheduler::yieldToken(){

        {
            std::lock_guard<std::mutex> guard(mutex_);
            current_ = (nextIndex_ <order_.size()) ? order_[nextIndex_++] : kNoThread;
        }
        cv_.notify_all();
    }

    void Scheduler::handToken(ThreadId id){

        {
            std::lock_guard<std::mutex> guard(mutex_);
            current_ = id;

        }
        cv_.notify_all();
    }
}