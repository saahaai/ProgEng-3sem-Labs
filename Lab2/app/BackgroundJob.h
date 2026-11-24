#pragma once

#include <QFutureWatcher>
#include <QString>
#include <QtConcurrentRun>

#include <exception>
#include <optional>
#include <utility>

template <class Result>
class BackgroundJob {
    struct Outcome {
        std::optional<Result> result;
        QString error;
    };
    QFutureWatcher<Outcome> watcher_;
    bool pending_ = false;

public:
    ~BackgroundJob() { watcher_.waitForFinished(); }
    bool running() const { return pending_; }

    template <class Finish>
    void onFinished(QObject* owner, Finish finish) {
        QObject::connect(&watcher_, &QFutureWatcher<Outcome>::finished, owner,
                         [this, finish = std::move(finish)] {
            pending_ = false;
            const auto outcome = watcher_.result();
            finish(outcome.result, outcome.error);
        });
    }

    template <class Work>
    void start(Work work) {
        pending_ = true;
        watcher_.setFuture(QtConcurrent::run([work = std::move(work)]() mutable {
            try {
                return Outcome{work(), {}};
            } catch (const std::exception& error) {
                return Outcome{{}, QString::fromUtf8(error.what())};
            } catch (...) {
                return Outcome{{}, QStringLiteral("Не удалось завершить операцию")};
            }
        }));
    }
};
