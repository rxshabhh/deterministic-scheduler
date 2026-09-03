#pragma once // to include once per translation unit

#include <condition_variable>
#include <cstddef>  // to declare size_t 
#include <limits>
#include <mutex>
#include <vector>

namespace il{

    using ThreadId = std::size_t;  // alias for size_t for better readability
    
    class Scheduler{
        public:
            static constexpr ThreadId kNoThread = std::numeric_limits<ThreadId>::max();
            
            // constexpr for compiling on compile time, no runtime work here

            explicit Scheduler(std::vector<ThreadId> order);

            // explicit to block implicit conversion of Scheduler

            void waitForTurn(ThreadId id);  // Block the threads if token is not there

            void yieldToken(); // give token to next thread following order

            void handToken(ThreadId id); // gives token to a specific thread, ignoring order
        
        private:
            std::mutex mutex_;
            std::condition_variable cv_;

            ThreadId current_{kNoThread};
            std::vector<ThreadId> order_;
            std::size_t nextIndex_{0};  // points to the index which will be granted the token next

            // here we used {} instead of =
            // for example: int res = 3.7; then res = 3
            // but if int res{3.7}, then error will be there as 3.7 is not an integer and data loss would be there
    };

}