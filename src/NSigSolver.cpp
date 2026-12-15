// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "NSigSolver.h"

#include <QElapsedTimer>
#include <QFile>
#include <QScopeGuard>
#include <QThread>
#include <QJsonArray>
#include <QPointer>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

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

QHash<QString, QString> NSigSolver::solveBlocking(const QString &source, bool preprocessed, const QStringList &challenges,
                                                  QString *error, QString *preprocessedOut)
{
    QHash<QString, QString> out;
    JSRuntime *rt = JS_NewRuntime();
    if (!rt) {
        *error = QStringLiteral("Cannot create the JavaScript runtime");
        return out;
    }
    JS_SetMaxStackSize(rt, 48 * 1024 * 1024); // the parser recurses deeply on a multi-megabyte player script
    JSContext *ctx = JS_NewContext(rt);
    const auto cleanup = qScopeGuard([&]() {
        if (ctx)
            JS_FreeContext(ctx);
        JS_FreeRuntime(rt);
    });
    if (!ctx) {
        *error = QStringLiteral("Cannot create the JavaScript context");
        return out;
    }

    const auto describe = [ctx]() {
        JSValue ex = JS_GetException(ctx);
        const char *s = JS_ToCString(ctx, ex);
        QString text = s ? QString::fromUtf8(s) : QStringLiteral("unknown error");
        JS_FreeCString(ctx, s);
        JSValue stack = JS_GetPropertyStr(ctx, ex, "stack");
        if (!JS_IsUndefined(stack)) {
            const char *st = JS_ToCString(ctx, stack);
            if (st)
                text += QLatin1Char('\n') + QString::fromUtf8(st).left(300);
            JS_FreeCString(ctx, st);
        }
        JS_FreeValue(ctx, stack);
        JS_FreeValue(ctx, ex);
        return text;
    };

    for (const char *name : {"polyfill.js", "meriyah-6.1.4.min.js", "astring-1.9.0.min.js", "yt.solver.core.js"}) {
        const QByteArray source = readResource(QString::fromLatin1(name)).toUtf8();
        if (source.isEmpty()) {
            *error = QStringLiteral("Missing solver script %1").arg(QLatin1String(name));
            return out;
        }
        JSValue r = JS_Eval(ctx, source.constData(), size_t(source.size()), name, JS_EVAL_TYPE_GLOBAL);
        if (JS_IsException(r)) {
            *error = QStringLiteral("%1: %2").arg(QLatin1String(name), describe());
            return out;
        }
        JS_FreeValue(ctx, r);
    }

    const QByteArray player = source.toUtf8();
    JSValue global = JS_GetGlobalObject(ctx);
    JS_SetPropertyStr(ctx, global, "playerSource", JS_NewStringLen(ctx, player.constData(), size_t(player.size())));
    JS_FreeValue(ctx, global);

    QJsonArray list;
    for (const QString &c : challenges)
        list.append(c);
    const QJsonObject request{{"type", "n"}, {"challenges", list}};
    const QByteArray requests = QJsonDocument(request).toJson(QJsonDocument::Compact);
    const QByteArray script = preprocessed
        ? "JSON.stringify(jsc({type:'preprocessed', preprocessed_player: playerSource, requests:[" + requests + "]}))"
        : "JSON.stringify(jsc({type:'player', player: playerSource, requests:[" + requests + "], output_preprocessed:true}))";
    JSValue result = JS_Eval(ctx, script.constData(), size_t(script.size()), "solve", JS_EVAL_TYPE_GLOBAL);
    if (JS_IsException(result)) {
        *error = describe();
        return out;
    }
    const char *json = JS_ToCString(ctx, result);
    const QByteArray text = json ? QByteArray(json) : QByteArray();
    JS_FreeCString(ctx, json);
    JS_FreeValue(ctx, result);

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

void NSigSolver::solve(const QString &source, bool preprocessed, const QStringList &challenges, const Done &done)
{
    QPointer<NSigSolver> self(this);
    QThread *thread = QThread::create([self, source, preprocessed, challenges, done]() {
        QElapsedTimer timer;
        timer.start();
        QString error, pre;
        const QHash<QString, QString> result = solveBlocking(source, preprocessed, challenges, &error, &pre);
        qInfo().noquote() << "NSigSolver: solved" << result.size() << "challenge(s) in" << timer.elapsed() << "ms"
                          << (preprocessed ? "(preprocessed player)" : "(raw player)") << error;
        if (!self)
            return;
        QMetaObject::invokeMethod(self.data(), [done, result, error, pre]() { done(result, error, pre); }, Qt::QueuedConnection);
    });
    thread->setStackSize(64 * 1024 * 1024);
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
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
