// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick

// Interface language. The texts in the code are Russian; i18n/<lang>.json maps them to other languages (most of them come
// from SmartTube's translations, see tools/gen_i18n.py). A missing text falls back to English, then to the Russian original.
// Loc.t() reads `language`, so every binding that calls it follows a language change at once.
QtObject {
    id: loc
    property string language: "ru"            // the "Язык" setting
    readonly property string uiLanguage: language === "kk" ? "ru" : language   // Kazakh has no translation: Russian stays
    property var table: ({})
    property var prefixes: []                 // keys that end with a space/newline: "Скорость: " + value
    property var suffixes: []                 // keys that start with a space/newline: value + " мин"
    readonly property var qtLocale: Qt.locale(({ ru: "ru_RU", en: "en_US", uk: "uk_UA", be: "be_BY", kk: "kk_KZ", de: "de_DE", fr: "fr_FR", es: "es_ES",
                                                 it: "it_IT", pt: "pt_BR", pl: "pl_PL", tr: "tr_TR", ar: "ar_SA", hi: "hi_IN", id: "id_ID",
                                                 ja: "ja_JP", ko: "ko_KR", zh: "zh_CN" })[uiLanguage] || "en_US")

    function load(code) {
        try {
            const x = new XMLHttpRequest()
            x.open("GET", Qt.resolvedUrl("i18n/" + code + ".json"), false)
            x.send()
            return JSON.parse(x.responseText)
        } catch (e) {
            return {}
        }
    }
    onUiLanguageChanged: {
        if (uiLanguage === "ru") { table = ({}); prefixes = []; suffixes = []; return }
        const merged = load("en")
        if (uiLanguage !== "en") {
            const own = load(uiLanguage)
            for (const k in own) merged[k] = own[k]
        }
        const pre = [], suf = []
        for (const k in merged) {
            if (/[ \n]$/.test(k)) pre.push(k)
            if (/^[ \n]/.test(k)) suf.push(k)
        }
        pre.sort((a, b) => b.length - a.length)
        suf.sort((a, b) => b.length - a.length)
        table = merged; prefixes = pre; suffixes = suf
    }
    Component.onCompleted: uiLanguageChanged()

    function t(s) {
        const tab = table                      // keeps the dependency on a language change
        if (uiLanguage === "ru" || typeof s !== "string" || s.length === 0) return s
        if (tab[s] !== undefined) return tab[s]
        const m = /^(<font[^>]*>●<\/font> )([\s\S]*)$/.exec(s)
        if (m) return m[1] + t(m[2])
        for (const k of prefixes)
            if (s.length > k.length && s.startsWith(k)) return tab[k] + s.substring(k.length)
        for (const k of suffixes)
            if (s.length > k.length && s.endsWith(k)) return s.substring(0, s.length - k.length) + tab[k]
        return s
    }
}
