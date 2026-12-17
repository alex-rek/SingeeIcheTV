// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "NSigSolver.h"

#include <QCryptographicHash>
#include <QElapsedTimer>
#include <QFile>
#include <QThread>
#include <QJsonArray>
#include <QPointer>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

#include <memory>

extern "C" {
#ifdef SINGEEICHETV_QUICKJS_NG
#include <quickjs.h>
#else
#include <quickjs/quickjs.h>
#endif
}

namespace {

QString readResource(const QString &name)
{
    QFile file(QStringLiteral(":/qt/qml/SingeeIcheTV/js/") + name);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

} // namespace

// A JavaScript runtime with the solver scripts loaded. Creating one costs about 40 ms, but handing it the (4 MB)
// preprocessed player costs seconds on a slow machine, so the worker thread keeps one session alive: the solver caches
// the compiled player (see getFromPrepared in yt.solver.core.js) and later videos only run the n-transform itself.
class NSigSolver::Session
{
public:
    ~Session()
    {
        if (m_ctx)
            JS_FreeContext(m_ctx);
        if (m_rt)
            JS_FreeRuntime(m_rt);
    }

    bool init(QString *error)
    {
        m_rt = JS_NewRuntime();
        if (!m_rt) {
            *error = QStringLiteral("Cannot create the JavaScript runtime");
            return false;
        }
        JS_SetMaxStackSize(m_rt, 48 * 1024 * 1024); // the parser recurses deeply on a multi-megabyte player script
        m_ctx = JS_NewContext(m_rt);
        if (!m_ctx) {
            *error = QStringLiteral("Cannot create the JavaScript context");
            return false;
        }
        for (const char *name : {"polyfill.js", "meriyah-6.1.4.min.js", "astring-1.9.0.min.js", "yt.solver.core.js"}) {
            const QByteArray source = readResource(QString::fromLatin1(name)).toUtf8();
            if (source.isEmpty()) {
                *error = QStringLiteral("Missing solver script %1").arg(QLatin1String(name));
                return false;
            }
            JSValue r = JS_Eval(m_ctx, source.constData(), size_t(source.size()), name, JS_EVAL_TYPE_GLOBAL);
            if (JS_IsException(r)) {
                *error = QStringLiteral("%1: %2").arg(QLatin1String(name), describe());
                return false;
            }
            JS_FreeValue(m_ctx, r);
        }
        return true;
    }

    // True when the player script handed over last time is the one given now (nothing to transfer again).
    bool reused() const { return m_reused; }

    QHash<QString, QString> solve(const QString &source, bool preprocessed, const QStringList &challenges, QString *error,
                                  QString *preprocessedOut)
    {
        QHash<QString, QString> out;
        // Hand the script over only when it changed: the JS string stays the same object, so the solver's cache hit is a
        // pointer comparison instead of a megabytes-long one.
        const QByteArray digest = QCryptographicHash::hash(
            QByteArrayView(reinterpret_cast<const char *>(source.constData()), source.size() * qsizetype(sizeof(QChar))),
            QCryptographicHash::Sha1);
        m_reused = digest == m_sourceDigest;
        if (!m_reused) {
            const QByteArray player = source.toUtf8();
            JSValue global = JS_GetGlobalObject(m_ctx);
            JS_SetPropertyStr(m_ctx, global, "playerSource", JS_NewStringLen(m_ctx, player.constData(), size_t(player.size())));
            JS_FreeValue(m_ctx, global);
            m_sourceDigest = digest;
        }

        QJsonArray list;
        for (const QString &c : challenges)
            list.append(c);
        const QJsonObject request{{"type", "n"}, {"challenges", list}};
        const QByteArray requests = QJsonDocument(request).toJson(QJsonDocument::Compact);
        const QByteArray script = preprocessed
            ? "JSON.stringify(jsc({type:'preprocessed', preprocessed_player: playerSource, requests:[" + requests + "]}))"
            : "JSON.stringify(jsc({type:'player', player: playerSource, requests:[" + requests + "], output_preprocessed:true}))";
        JSValue result = JS_Eval(m_ctx, script.constData(), size_t(script.size()), "solve", JS_EVAL_TYPE_GLOBAL);
        if (JS_IsException(result)) {
            *error = describe();
            m_failed = true;
            return out;
        }
        const char *json = JS_ToCString(m_ctx, result);
        const QByteArray text = json ? QByteArray(json) : QByteArray();
        JS_FreeCString(m_ctx, json);
        JS_FreeValue(m_ctx, result);
        if (!preprocessed)
            JS_RunGC(m_rt); // the raw script and its syntax tree are garbage now

        const QJsonObject top = QJsonDocument::fromJson(text).object();
        if (preprocessedOut)
            *preprocessedOut = top.value("preprocessed_player").toString();
        if (top.value("type").toString() == QLatin1String("error")) {
            *error = top.value("error").toString();
            return out;
        }
        const QJsonObject response = top.value("responses").toArray().at(0).toObject();
        if (response.value("type").toString() != QLatin1String("result")) {
            *error = response.value("error").toString(QStringLiteral("The solver returned no result"));
            return out;
        }
        const QJsonObject data = response.value("data").toObject();
        for (auto it = data.begin(); it != data.end(); ++it)
            out.insert(it.key(), it.value().toString());
        return out;
    }

    // After a JavaScript exception the context may be in an odd state: the caller drops the session.
    bool failed() const { return m_failed; }

private:
    QString describe()
    {
        JSValue ex = JS_GetException(m_ctx);
        const char *s = JS_ToCString(m_ctx, ex);
        QString text = s ? QString::fromUtf8(s) : QStringLiteral("unknown error");
        JS_FreeCString(m_ctx, s);
        JSValue stack = JS_GetPropertyStr(m_ctx, ex, "stack");
        if (!JS_IsUndefined(stack)) {
            const char *st = JS_ToCString(m_ctx, stack);
            if (st)
                text += QLatin1Char('\n') + QString::fromUtf8(st).left(300);
            JS_FreeCString(m_ctx, st);
        }
        JS_FreeValue(m_ctx, stack);
        JS_FreeValue(m_ctx, ex);
        return text;
    }

    JSRuntime *m_rt = nullptr;
    JSContext *m_ctx = nullptr;
    QByteArray m_sourceDigest;
    bool m_reused = false;
    bool m_failed = false;
};

// Lives on the solver's worker thread and owns the long-lived session.
class NSigSolver::Worker : public QObject
{
public:
    QHash<QString, QString> run(const QString &source, bool preprocessed, const QStringList &challenges, QString *error,
                                QString *preprocessedOut, bool *reused)
    {
        if (!m_session) {
            auto session = std::make_unique<Session>();
            if (!session->init(error))
                return {};
            m_session = std::move(session);
        }
        const QHash<QString, QString> out = m_session->solve(source, preprocessed, challenges, error, preprocessedOut);
        *reused = m_session->reused();
        if (m_session->failed())
            m_session.reset();
        return out;
    }

private:
    std::unique_ptr<Session> m_session;
};

QHash<QString, QString> NSigSolver::solveBlocking(const QString &source, bool preprocessed, const QStringList &challenges,
                                                  QString *error, QString *preprocessedOut)
{
    Session session;
    if (!session.init(error))
        return {};
    return session.solve(source, preprocessed, challenges, error, preprocessedOut);
}

NSigSolver::~NSigSolver()
{
    if (m_thread) {
        m_thread->quit();
        m_thread->wait(); // the worker (and the JavaScript session in it) is deleted on its own thread when it finishes
    }
}

void NSigSolver::solve(const QString &source, bool preprocessed, const QStringList &challenges, const Done &done)
{
    if (!m_thread) {
        m_thread = new QThread(this);
        m_thread->setStackSize(64 * 1024 * 1024);
        m_worker = new Worker;
        m_worker->moveToThread(m_thread);
        connect(m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
        m_thread->start();
    }
    QPointer<NSigSolver> self(this);
    Worker *worker = m_worker;
    // One job at a time, in order, on the worker thread.
    QMetaObject::invokeMethod(worker, [self, worker, source, preprocessed, challenges, done]() {
        QElapsedTimer timer;
        timer.start();
        QString error, pre;
        bool reused = false;
        const QHash<QString, QString> result = worker->run(source, preprocessed, challenges, &error, &pre, &reused);
        qInfo().noquote() << "NSigSolver: solved" << result.size() << "challenge(s) in" << timer.elapsed() << "ms"
                          << (preprocessed ? "(preprocessed player" : "(raw player") << (reused ? ", compiled player reused)" : ")") << error;
        if (!self)
            return;
        QMetaObject::invokeMethod(self.data(), [done, result, error, pre]() { done(result, error, pre); }, Qt::QueuedConnection);
    }, Qt::QueuedConnection);
}

QString NSigSolver::nValue(const QString &url)
{
    static const QRegularExpression re(QStringLiteral("[?&]n=([^&]+)"));
    const auto m = re.match(url);
    return m.hasMatch() ? m.captured(1) : QString();
}

QString NSigSolver::replaceN(const QString &url, const QString &newValue)
{
    static const QRegularExpression re(QStringLiteral("([?&]n=)[^&]+"));
    QString copy = url;
    return copy.replace(re, QStringLiteral("\\1") + newValue);
}
