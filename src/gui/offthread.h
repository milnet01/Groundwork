// Work a window must not wait for: a program that can wait on a slow drive
// or the network.
#pragma once

#include <QObject>
#include <QThread>

#include <functional>
#include <memory>

namespace gw {

// Runs work on its own thread, then hands its result to then on receiver's
// thread, only while receiver exists: a page can go while work runs.
template<typename Result>
void runOffThread(QObject *receiver, std::function<Result()> work, std::function<void(const Result &)> then)
{
    auto result = std::make_shared<Result>();
    QThread *thread = QThread::create([work = std::move(work), result] { *result = work(); });
    QObject::connect(thread, &QThread::finished, receiver, [result, then = std::move(then)] { then(*result); });
    QObject::connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

} // namespace gw
