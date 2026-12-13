#pragma once
#include <atomic>
#include <condition_variable>
#include <cfenv>
#include <exception>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>
namespace tanktics {
// One bounded worker plus the caller. The batch completes before any inputs
// may change or results are published; no simulation tasks belong here.
class MeshRasterWorkers {
 std::mutex runMutex,stateMutex;std::condition_variable ready,done;
 bool stop=false,pending=false,finished=false;size_t count=0;
 std::atomic<size_t> next{0};std::function<void(size_t)> action;
 std::vector<std::exception_ptr> errors;std::fenv_t environment{};
 void drain(){for(;;){const size_t i=next.fetch_add(1,std::memory_order_relaxed);if(i>=count)break;try{action(i);}catch(...){errors[i]=std::current_exception();}}}
 void loop(){std::unique_lock<std::mutex> lock(stateMutex);for(;;){ready.wait(lock,[&](){return stop||pending;});if(stop)return;lock.unlock();std::fesetenv(&environment);drain();lock.lock();pending=false;finished=true;done.notify_one();}}
 std::thread worker;
public:
 MeshRasterWorkers():worker([this](){loop();}){}
 ~MeshRasterWorkers(){std::lock_guard<std::mutex> running(runMutex);{std::lock_guard<std::mutex> lock(stateMutex);stop=true;}ready.notify_one();worker.join();}
 MeshRasterWorkers(const MeshRasterWorkers&)=delete;MeshRasterWorkers& operator=(const MeshRasterWorkers&)=delete;
 void run(size_t n,std::function<void(size_t)> task){if(n<2){for(size_t i=0;i<n;i++)task(i);return;}std::lock_guard<std::mutex> running(runMutex);{std::lock_guard<std::mutex> lock(stateMutex);action=std::move(task);count=n;next.store(0,std::memory_order_relaxed);errors.assign(n,{});std::fegetenv(&environment);finished=false;pending=true;}ready.notify_one();drain();{std::unique_lock<std::mutex> lock(stateMutex);done.wait(lock,[&](){return finished;});action={};}for(const auto& error:errors)if(error)std::rethrow_exception(error);}
};
}
