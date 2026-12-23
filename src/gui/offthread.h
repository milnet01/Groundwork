// Work a window must not wait for: a program that can wait on a slow drive
// or the network.
#pragma once

#include <QCoreApplication>
#include <QObject>
#include <QThread>

#include <functional>
#include <memory>

namespace gw {

// Work that reads the static catalogue or file-level statics, as the checks,
// a saved file's read, gathering and GitHub's survey do: the program's end
// waits for its thread rather than run destructors under it.
inline void waitAtTheEnd(QThread *thread)
{
    QObject::connect(qApp, &QCoreApplication::aboutToQuit, thread, [thread] { thread->wait(); });
}

// Runs work on its own thread, then hands its result to then on receiver's
// thread, only while receiver exists: a page can go while work runs.
// Returns the started thread, for waitAtTheEnd.
template<typename Result>
QThread *runOffThread(QObject *receiver, std::function<Result()> work, std::function<void(const Result &)> then)
{
    auto result = std::make_shared<Result>();
    QThread *thread = QThread::create([work = std::move(work), result] { *result = work(); });
    QObject::connect(thread, &QThread::finished, receiver, [result, then = std::move(then)] { then(*result); });
    QObject::connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
    return thread;
}

} // namespace gw
