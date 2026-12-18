// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Window
import SingeeIcheTV

Window {
    id: root
    width: 1280
    height: 720
    visible: true
    color: "#000000"
    title: "SingeeIcheTV"
    visibility: startFullscreen ? Window.FullScreen : Window.Windowed

    property bool playing: false
    readonly property bool headerHidden: !!pages[tab] && pages[tab].compact === true
    // 0 Search, 1 Home, 2 Subscriptions, 3 Account, 4 History, 5 Playlists, 6 Watch later, 7 Liked, 9 Settings (8 is unused)
    property int tab: 1
    readonly property var pages: [searchPage, homePage, subsPage, signInPage, historyPage, playlistsPage,
                                  null, null, // 6, 7: unused (Watch later and Liked are playlists now)
                                  settingsPage, channelPage,
                                  livePage, kidsPage, sportsPage, musicPage, channelsPage, myVideosPage]
    // "Настроить разделы": the ones ticked off in Settings → Общие are left out of the side panel (Settings itself always stays).
    readonly property var sections: allSections.filter(sec => sec.tab === 8 || root.checkValue("sec_" + sec.tab))
    readonly property var allSections: [
        { name: "Главная",         icon: "icon_home", tab: 1 },
        { name: "В эфире",         glyph: "live", tab: 10 },
        { name: "Детям",           glyph: "kids", tab: 11 },
        { name: "Спорт",           glyph: "sports", tab: 12 },
        { name: "Музыка",          glyph: "music", tab: 13 },
        { name: "Каналы",          icon: "action_channel", tab: 14 },
        { name: "Подписки",        icon: "icon_subscriptions", tab: 2 },
        { name: "История",         icon: "icon_history", tab: 4 },
        { name: "Плейлисты",       icon: "icon_playlists", tab: 5 },
        { name: "Ваши видео",      icon: "action_queue", tab: 15 },
        { name: "Настройки",       icon: "icon_settings", tab: 8 }
    ]
    function sectionIndexOfTab(t) {
        for (var i = 0; i < sections.length; ++i)
            if (sections[i].tab === t) return i
        return 0
    }

    property string clockTime: ""
    property string clockDate: ""
    function updateClock() {
        var d = new Date()
        clockTime = Qt.formatTime(d, root.checkValue("time24") ? "h:mm" : "h:mm AP")
        clockDate = d.toLocaleDateString(Loc.qtLocale, "ddd d MMM")
    }
    Timer { interval: 10000; running: true; repeat: true; triggeredOnStart: true; onTriggered: root.updateClock() }

    function fmt(s) {
        if (!isFinite(s) || s < 0) s = 0
        var h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), sec = Math.floor(s % 60)
        var ss = (sec < 10 ? "0" : "") + sec
        return h > 0 ? h + ":" + (m < 10 ? "0" : "") + m + ":" + ss : m + ":" + ss
    }

    property string currentId: ""
    // The list the video was chosen from: Previous/Next walk through it, and it plays on by itself.
    property var queueModel: null // the list model itself: the player shows it as a row of cards
    property var queue: []
    readonly property int queueIndex: queue.indexOf(currentId)
    readonly property bool hasNext: queueIndex >= 0 && queueIndex + 1 < queue.length
    readonly property bool hasPrevious: queueIndex > 0
    function playQueued(offset) {
        const i = queueIndex + offset
        if (queueIndex >= 0 && i >= 0 && i < queue.length) playVideo(queue[i], queueModel)
    }
    // A video that did not come from a list gets YouTube's suggestions as its queue.
    function useRelated(videoId) {
        root.queueModel = related.videos
        root.queue = [videoId]
        related.load(videoId)
    }
    function playVideo(videoId, model) {
        if (!videoId) return
        root.qualityOverride = 0
        resolver.setVideoPreset(String(root.settingValue("videoPreset")))
        root.videoItagOverride = 0
        root.audioItagOverride = 0
        root.likeState = 0
        root.resumeAt = 0
        root.closePanel()
        root.currentId = videoId
        if (model && model !== related.videos) {
            related.cancel()
            root.queueModel = model
            root.queue = model.videoIds()
        } else {
            useRelated(videoId)
        }
        root.playing = true
        root.currentId = videoId
        player.setSpeed(root.initialSpeed(videoId))
        playerKeys.seekTarget = -1
        resolver.resolve(videoId, root.maxHeightNow(), 0, 0, root.audioLangPref)
        playerKeys.zone = 1
        playerKeys.btn1 = 0
        playerKeys.btn2 = 0
        playerKeys.loopOn = false
        playerKeys.showUi()
        playerKeys.forceActiveFocus()
    }

    // The video played to its end: do what the Playback mode setting says (the repeat button overrides it).
    // Speed of a video that is about to start, and keeping the speed the viewer picks (Запоминать скорость).
    function initialSpeed(videoId) {
        const mode = String(settingValue("speedMode"))
        if (mode === "all") return Number(appSettings.value("lastSpeed", settingValue("defaultSpeed")))
        if (mode === "each") {
            const map = JSON.parse(String(appSettings.value("speedMap", "{}")))
            if (map[videoId] !== undefined) return Number(map[videoId])
        }
        return Number(settingValue("defaultSpeed"))
    }
    function speedPicked(v) {
        player.setSpeed(v)
        const mode = String(settingValue("speedMode"))
        if (mode === "all") appSettings.setValue("lastSpeed", v)
        else if (mode === "each" && root.currentId.length > 0) {
            const map = JSON.parse(String(appSettings.value("speedMap", "{}")))
            delete map[root.currentId]
            map[root.currentId] = v
            const keys = Object.keys(map)
            for (let i = 0; i < keys.length - 300; ++i) delete map[keys[i]]
            appSettings.setValue("speedMap", JSON.stringify(map))
        }
    }
    property real speedBeforeToggle: 0
    function toggleSpeed() {
        if (Math.abs(player.speed - 1) > 0.01) { speedBeforeToggle = player.speed; speedPicked(1) }
        else speedPicked(speedBeforeToggle > 0 ? speedBeforeToggle : (Number(settingValue("defaultSpeed")) !== 1 ? Number(settingValue("defaultSpeed")) : 1.5))
        showToast("Скорость: " + player.speed + "x")
    }
    function replayCurrent() {
        root.resumeAt = 0
        resolver.resolve(root.currentId, root.maxHeightNow(), root.videoItagOverride, root.audioItagOverride, root.audioLangPref)
    }
    function playbackEnded() {
        skipPromptTo = 0
        if (playerKeys.loopOn) { replayCurrent(); return }
        const mode = String(root.settingValue("afterEnd"))
        const fromList = root.queueModel !== related.videos
        if (mode === "repeat") replayCurrent()
        else if (mode === "next") { if (root.hasNext) root.playQueued(1); else root.stopPlayback() }
        else if (mode === "playlist") { if (fromList && root.hasNext) root.playQueued(1); else root.stopPlayback() }
        else if (mode === "reverse") { if (root.hasPrevious) root.playQueued(-1); else root.stopPlayback() }
        else if (mode === "shuffle") {
            if (root.queue.length > 1) {
                let i = queueIndex
                while (i === queueIndex) i = Math.floor(Math.random() * root.queue.length)
                root.playVideo(root.queue[i], root.queueModel)
            } else root.stopPlayback()
        }
        else if (mode === "pause") playerKeys.showUi()
        else root.stopPlayback()
    }
    function stopPlayback() {
        sponsor.clear()
        root.panelOpen = false
        root.panelStack = []
        resolver.cancel()
        related.cancel()
        player.stop()
        root.playing = false
        root.pages[root.tab].focusContent()
    }

    // ---- Right-hand panel of the player: settings, description, queue, playlists ----
    property var panelStack: []
    property bool panelOpen: false
    property int qualityOverride: 0   // quality picked in the panel for this video; 0 = the Settings value
    property double resumeAt: 0       // where to continue after the stream was resolved again
    property int likeState: 0         // 1 liked, -1 disliked, as far as this session knows
    property bool addingToPlaylist: false

    function maxHeightNow() { return root.qualityOverride > 0 ? root.qualityOverride : appSettings.maxHeight }
    function showToast(text) { skipToast.text = Loc.t(text); skipToastTimer.restart() }

    function openPanel(page) {
        root.panelStack = [page]
        sidePanel.page = page
        root.panelOpen = true
        sidePanel.forceActiveFocus()
    }
    function pushPage(page) {
        root.panelStack = root.panelStack.concat([page])
        sidePanel.page = page
    }
    function closePanel() {
        if (!root.panelOpen) return
        root.panelOpen = false
        root.panelStack = []
        root.addingToPlaylist = false
        if (!root.playing) { root.pages[root.tab].focusContent(); return }
        playerKeys.forceActiveFocus()
        playerKeys.showUi()
    }
    function panelBack() {
        if (root.panelStack.length > 1) {
            root.panelStack = root.panelStack.slice(0, -1)
            sidePanel.page = root.panelStack[root.panelStack.length - 1]
        } else {
            closePanel()
        }
    }

    function settingsPage() {
        return { title: "Воспроизведение", items: [
            { id: "quality", label: "Качество", value: root.maxHeightNow() + "p" },
            { id: "speed", label: "Скорость", value: player.speed + "x" },
            { id: "subs", label: "Субтитры", value: "" },
            { id: "lang", label: "Язык видео", value: root.currentLanguageName() },
            { id: "vfmt", label: "Видеоформат", value: root.currentFormatLabel("v") },
            { id: "afmt", label: "Аудиоформат", value: root.currentFormatLabel("a") },
            { id: "zoom", label: "Видео зум", value: root.zoomLabel() },
            { id: "buffer", label: "Видеобуфер", value: root.bufferLabel() },
            { id: "sleepopt", label: "Таймер сна", value: root.sleepMinutes > 0 ? root.sleepMinutes + " мин" : "Выключен" } ] }
    }
    // Video zoom / buffer of the player panel (kept for this run only).
    readonly property var bufferModes: settingDefs.buffer.opts
    readonly property string zoomMode: String(settingValue("zoom"))
    readonly property string bufferMode: String(settingValue("buffer"))
    function labelOf(list, id) { for (const o of list) if (o[0] === id) return o[1]; return id }
    function zoomLabel() { return labelOf(zoomModes, zoomMode) }
    function bufferLabel() { return labelOf(bufferModes, bufferMode) }
    function zoomPage() {
        const items = []
        for (const o of zoomModes) items.push({ id: "z:" + o[0], label: o[1], check: o[0] === zoomMode })
        return { title: "Видео зум", items: items }
    }
    function bufferPage() {
        const items = []
        for (const o of bufferModes) items.push({ id: "b:" + o[0], label: o[1], check: o[0] === bufferMode })
        return { title: "Видеобуфер", items: items }
    }
    function applyZoom() {
        const zoomMode = String(settingValue("zoom"))
        player.setOption("keepaspect", zoomMode === "stretch" ? "no" : "yes")
        player.setOption("panscan", zoomMode === "fill" ? "1.0" : "0")
        const pct = Number(zoomMode)
        player.setOption("video-zoom", pct > 0 ? String(Math.log(pct / 100) / Math.LN2) : "0")
    }
    function applyBuffer() { player.setOption("demuxer-max-bytes", String(settingValue("buffer")) + "MiB") }
    // Exact streams picked in the panel (itags from resolver.videoFormats / audioFormats); 0 = automatic.
    property int videoItagOverride: 0
    property int audioItagOverride: 0
    // Audio language ("ru", ...) chosen under "Язык видео"; kept for the following videos of this run, "" = original.
    readonly property string audioLangPref: String(settingValue("audioLang"))
    function currentLanguageName() {
        for (const l of resolver.audioLanguages) if (l.lang === resolver.audioLanguage) return l.name
        return ""
    }
    function languagePage() {
        const items = []
        for (const o of settingDefs.audioLang.opts)
            items.push({ id: "l:" + o[0], label: o[1], check: o[0] === root.audioLangPref })
        return { title: "Язык видео", items: items }
    }
    function currentFormatLabel(kind) {
        const list = kind === "v" ? resolver.videoFormats : resolver.audioFormats
        const cur = kind === "v" ? resolver.videoItag : resolver.audioItag
        for (const f of list) if (f.itag === cur) return f.label
        return ""
    }
    function formatPage(kind) {
        const list = kind === "v" ? resolver.videoFormats : resolver.audioFormats
        const current = kind === "v" ? resolver.videoItag : resolver.audioItag
        const items = []
        for (const f of list) items.push({ id: "f:" + kind + ":" + f.itag, label: f.label, check: f.itag === current })
        return { title: kind === "v" ? "Видеоформат" : "Аудиоформат", items: items }
    }
    function qualityPage() {
        const items = []
        for (const h of [360, 480, 720, 1080, 1440, 2160])
            items.push({ id: "q:" + h, label: h + "p", check: h === root.maxHeightNow() })
        return { title: "Качество", items: items }
    }
    function speedPage() {
        const items = []
        for (const s of [0.25, 0.5, 0.75, 1.0, 1.25, 1.5, 1.75, 2.0, 2.25, 2.5, 2.75, 3.0, 3.25, 3.5, 3.75, 4.0])
            items.push({ id: "s:" + s, label: s + "x", check: Math.abs(s - player.speed) < 0.01 })
        return { title: "Скорость", items: items }
    }
    function subsPage() {
        const items = [{ id: "sub:off", label: "Выключены" }]
        const tracks = resolver.captionTracks
        for (var i = 0; i < tracks.length; ++i)
            items.push({ id: "sub:" + i, label: tracks[i].label })
        if (tracks.length === 0) items[0].label = "Субтитров у этого видео нет"
        return { title: "Субтитры", items: items }
    }
    function infoPage() {
        const d = resolver.details
        var head = (d.title || player.mediaTitle) + "\n"
        if (d.author) head += d.author + "\n"
        if (d.views) head += Number(d.views).toLocaleString(Loc.qtLocale, "f", 0) + Loc.t(" просмотров") + "\n"
        return { title: "Описание", text: head + "\n" + (d.description || Loc.t("Описания нет.")) }
    }
    function queuePage() {
        const items = []
        const m = root.queueModel
        for (var i = 0; m && i < m.size(); ++i) {
            const id = m.videoIdAt(i)
            if (id.length > 0) items.push({ id: "v:" + id, label: m.titleAt(i), check: id === root.currentId ? true : undefined })
        }
        return { title: "Очередь", items: items }
    }
    property string commentsFor: ""
    function openComments() {
        if (root.commentsFor !== root.currentId) {
            root.commentsFor = root.currentId
            comments.load(root.currentId)
        }
        root.openPanel({ title: "Комментарии", comments: true })
    }
    function commentsStatusText() {
        return comments.busy && comments.items.length === 0 ? "Загрузка…"
             : comments.items.length === 0 ? comments.error : ""
    }
    function playlistsPage() {
        const items = [{ id: "pl:WL", label: "Смотреть позже" }]
        const g = playlistFeed.grid
        for (var i = 0; i < g.size(); ++i) {
            const browse = g.playlistAt(i)
            if (browse.length > 2) items.push({ id: "pl:" + browse.substring(2), label: g.titleAt(i) })
        }
        return { title: "Добавить в плейлист", items: items }
    }

    // ---- Settings (cards on the Settings tab open these pages in the same right-hand panel) ----
    readonly property var sbActionOpts: [["none", "Ничего не делать"], ["skip", "Только пропуск"], ["notify", "Пропуск с уведомлением"], ["confirm", "Диалог подтверждения"]]
    readonly property var sbCategories: ["sponsor", "intro", "outro", "interaction", "selfpromo", "music_offtopic", "preview", "filler"]
    function rangeOpts(from, to, step, fmt) {
        const out = []
        for (let v = from; v <= to + 1e-9; v += step) {
            const x = Math.round(v * 1000) / 1000
            out.push([x, fmt(x)])
        }
        return out
    }
    function hoursLabel(minutes) {
        if (minutes === 0) return "Выключен"
        const h = minutes / 60
        if (h !== Math.floor(h)) return String(h) + " часа"
        const t = h % 10, hh = h % 100
        return h + (t === 1 && hh !== 11 ? " час" : (t >= 2 && t <= 4 && (hh < 12 || hh > 14) ? " часа" : " часов"))
    }
    // SmartTube's "Профили видео": height, frame rate and codec; the best stream up to that height is taken (see chooseStreams).
    readonly property var videoPresets: {
        const list = [["", "Без профиля"]]
        const heights = [2160, 1440, 1080, 720, 480, 360, 240, 144]
        for (const h of heights)
            for (const fps of (h >= 360 ? [60, 30] : [30]))
                for (const codec of (h >= 1440 ? ["vp9", "av01"] : ["avc", "vp9", "av01"]))
                    list.push([h + "," + fps + "," + codec, (h + "p").padEnd(8) + (fps + "fps").padEnd(8) + codec])
        return list
    }
    readonly property var zoomModes: [["default", "По умолчанию"], ["fill", "По ширине или высоте (обрезать)"], ["stretch", "Растянуть"]]
        .concat(rangeOpts(50, 95, 5, v => v + "%").map(o => ["" + o[0], o[1]]))
        .concat(rangeOpts(96, 100, 1, v => v + "%").map(o => ["" + o[0], o[1]]))
        .concat(rangeOpts(105, 300, 5, v => v + "%").map(o => ["" + o[0], o[1]]))
    readonly property var settingDefs: ({
        startSection: { label: "Загружаться в раздел", def: 1,
            opts: [[1, "Главная"], [2, "Подписки"], [4, "История"], [5, "Плейлисты"], [6, "Смотреть позже"], [7, "Понравившиеся"]] },
        afterEnd: { label: "Режим воспроизведения", def: "close",
            opts: [["next", "Воспроизводить видео непрерывно"], ["repeat", "Повторять текущее видео"], ["shuffle", "Перемешивать любой плейлист"],
                   ["playlist", "Воспроизводить непрерывно только видео из плейлиста"], ["reverse", "Воспроизвести плейлист или видео с канала в обратном порядке"],
                   ["pause", "Ставить воспроизведение на паузу после каждого видео"], ["close", "Завершать воспроизведение после одного видео"]] },
        exitMode: { label: "Выход из приложения", def: "double",
            opts: [["none", "Не выходить"], ["double", "Двойное назад"], ["single", "Одинарное назад"]] },
        sb_sponsor: { label: "<font color='#00d400'>●</font> Спонсорский блок", def: "notify", opts: root.sbActionOpts },
        sb_intro: { label: "<font color='#00ffff'>●</font> Вступление", def: "notify", opts: root.sbActionOpts },
        sb_outro: { label: "<font color='#0202ed'>●</font> Заключительный экран/титры", def: "notify", opts: root.sbActionOpts },
        sb_interaction: { label: "<font color='#cc00ff'>●</font> Напоминание о подписке", def: "notify", opts: root.sbActionOpts },
        sb_selfpromo: { label: "<font color='#ffff00'>●</font> Самореклама", def: "notify", opts: root.sbActionOpts },
        sb_music_offtopic: { label: "<font color='#ff9900'>●</font> Немузыкальная секция клипа", def: "none", opts: root.sbActionOpts },
        sb_preview: { label: "<font color='#008fd6'>●</font> Содержание предыдущего эпизода", def: "none", opts: root.sbActionOpts },
        sb_filler: { label: "<font color='#7300ff'>●</font> Отход от темы (оффтопик)", def: "none", opts: root.sbActionOpts },
        defaultSpeed: { label: "Скорость по умолчанию", def: 1,
            opts: root.rangeOpts(0.25, 4, 0.25, v => v + "x") },
        thumbSource: { label: "Откуда брать миниатюры карточек", def: "default",
            opts: [["default", "По умолчанию"], ["1", "Начало видео"], ["2", "Середина видео"], ["3", "Конец видео"]] },
        gridScale: { label: "Масштаб сетки роликов", def: 1,
            opts: root.rangeOpts(0.7, 1.3, 0.1, v => Math.round(v * 100) + "%") },
        videoPreset: { label: "Профили видео", def: "", opts: root.videoPresets },
        speedMode: { label: "Запоминать скорость", def: "none",
            opts: [["none", "Не запоминать"], ["all", "Одинаковая скорость на всех видео"], ["each", "На каждом видео своя скорость"]] },
        okMode: { label: "Поведение кнопки OK", def: "ui",
            opts: [["ui", "Только интерфейс"], ["uiPause", "Интерфейс и пауза"], ["pause", "Только пауза"], ["speed", "Включение/выключение скорости"]] },
        seekType: { label: "Поведение перемотки", def: "regular",
            opts: [["regular", "Обычное"], ["pause", "С подтверждением (пауза во время перемотки)"], ["play", "С подтверждением (играть во время перемотки)"]] },
        zoom: { label: "Видео зум", def: "default", opts: root.zoomModes },
        buffer: { label: "Видеобуфер", def: "50",
            opts: [["50", "Низкий"], ["100", "Средний"], ["200", "Высокий"], ["400", "Самый высокий"]] },
        audioDelay: { label: "Смещение аудио", def: 0,
            opts: root.rangeOpts(-2, 2, 0.1, v => v === 0 ? "Выключено" : (v > 0 ? "+" : "") + String(v).replace(".", ",") + " сек") },
        volume: { label: "Громкость", def: 100, opts: root.rangeOpts(0, 300, 5, v => v + "%") },
        pixelRatio: { label: "Соотношение сторон пикселя", def: "1",
            opts: [["1", "1:1 (16:9 display)"], ["1.11111", "1.11111:1 (16:10 display)"], ["1.3333", "1.3333:1 (4:3 display)"],
                   ["0.75", "0.75:1 (64:27 display)"], ["0.7442", "0.7442:1 (43:18 display)"], ["0.7407", "0.7407:1 (12:5 display)"]] },
        hideUi: { label: "Скрывать интерфейс", def: 5,
            opts: root.rangeOpts(1, 15, 1, v => v + " сек.").concat([[0, "Никогда"]]) },
        seekStep: { label: "Интервал перемотки", def: 10,
            opts: [1, 2, 3, 5, 7, 10, 15, 20, 30, 60].map(v => [v, v + " сек"]) },
        sleep: { label: "Таймер сна", def: 0,
            opts: root.rangeOpts(0, 600, 30, v => root.hoursLabel(v)) },
        maxHeight: { label: "Максимальное качество", def: 1080,
            opts: [[360, "360p"], [480, "480p"], [720, "720p"], [1080, "1080p"], [1440, "1440p"], [2160, "2160p"]] },
        subStyle: { label: "Стиль субтитров", def: "default",
            opts: [["default", "Обычные"], ["white_transparent", "Белые на прозрачном фоне"], ["white_semi", "Белые на полупрозрачном фоне"],
                   ["white_black", "Белые на чёрном фоне"], ["yellow_transparent", "Жёлтые на прозрачном фоне"],
                   ["yellow_semi", "Жёлтые на полупрозрачном фоне"], ["yellow_black", "Жёлтые на чёрном фоне"]] },
        subScaleX: { label: "Масштаб субтитров", def: 1,
            opts: root.rangeOpts(0.1, 2, 0.1, v => v.toFixed(1) + "x") },
        subShift: { label: "Нижний сдвиг субтитров", def: 0,
            opts: root.rangeOpts(0, 100, 2.5, v => String(v).replace(".", ",") + "%") },
        language: { label: "Язык", def: "ru",
            opts: [["ru", "Русский"], ["en", "English"], ["uk", "Українська"], ["be", "Беларуская"], ["kk", "Қазақша"], ["de", "Deutsch"],
                   ["fr", "Français"], ["es", "Español"], ["it", "Italiano"], ["pt", "Português"], ["pl", "Polski"], ["tr", "Türkçe"],
                   ["ar", "العربية"], ["hi", "हिन्दी"], ["id", "Indonesia"], ["ja", "日本語"], ["ko", "한국어"], ["zh", "中文"]] },
        country: { label: "Страна", def: "US",
            opts: [["US", "США"], ["RU", "Россия"], ["UA", "Украина"], ["BY", "Беларусь"], ["KZ", "Казахстан"], ["GB", "Великобритания"],
                   ["DE", "Германия"], ["FR", "Франция"], ["ES", "Испания"], ["IT", "Италия"], ["PL", "Польша"], ["TR", "Турция"],
                   ["BR", "Бразилия"], ["IN", "Индия"], ["ID", "Индонезия"], ["JP", "Япония"], ["KR", "Южная Корея"], ["CA", "Канада"],
                   ["AU", "Австралия"], ["IL", "Израиль"], ["GE", "Грузия"], ["AM", "Армения"], ["AZ", "Азербайджан"], ["UZ", "Узбекистан"]] },
        audioLang: { label: "Язык видео", def: "",
            opts: [["", "По умолчанию"], ["ru", "Русский"], ["en", "Английский"], ["uk", "Украинский"], ["be", "Белорусский"],
                   ["kk", "Казахский"], ["de", "Немецкий"], ["fr", "Французский"], ["es", "Испанский"], ["it", "Итальянский"], ["pt", "Португальский"],
                   ["pl", "Польский"], ["tr", "Турецкий"], ["ar", "Арабский"], ["hi", "Хинди"], ["bn", "Бенгальский"], ["id", "Индонезийский"],
                   ["ja", "Японский"], ["ko", "Корейский"], ["zh", "Китайский"]] },
        sbMin: { label: "Игнорировать короткие сегменты", def: 0,
            opts: root.rangeOpts(0, 20, 0.5, v => v === 0 ? "Отключено" : String(v).replace(".", ",") + " сек") }
    })
    readonly property var settingToggles: ({
        startFullscreen: { label: "Запускать на весь экран", note: "Действует после перезапуска." },
        hardwareDecoding: { label: "Аппаратное декодирование", note: "Выключите, если видео чёрное или идёт рывками. Действует после перезапуска." },
        sponsorBlock: { label: "Включить SponsorBlock", note: "" },
        deArrow: { label: "Честные названия и превью (DeArrow)", note: "" }
    })
    readonly property var settingGroups: ({
        "Общие": ["o:startSection", "k:Настроить разделы", "k:Скрывать содержимое", "o:exitMode", "t:startFullscreen", "t:hardwareDecoding"],
        "Главный экран": ["k:Кнопки в верхней части главного окна", "k:Стиль карточек", "o:thumbSource", "o:gridScale", "k:Часы и формат времени"],
        "Плеер": ["o:afterEnd", "o:videoPreset", "k:Настроить кнопки плеера", "o:maxHeight", "o:buffer", "o:zoom", "o:defaultSpeed", "o:speedMode", "o:audioDelay", "o:volume", "o:okMode",
                  "o:hideUi", "o:seekType", "o:seekStep", "o:pixelRatio", "o:audioLang", "o:sleep", "k:Разное"],
        "Субтитры": ["o:subStyle", "o:subScaleX", "o:subShift"],
        "Язык/Страна": ["o:language", "o:country"],
        "Поиск": ["k:Параметры поиска"],
        "Бэкап и восстановление": ["a:backup", "a:restore"],
        "SponsorBlock": ["t:sponsorBlock", "g:Выбрать действие", "k:Цветовые метки на шкале прогресса", "o:sbMin", "k:Прочее (SponsorBlock)", "a:sbStatus", "a:sbAbout"],
        "Выбрать действие": ["o:sb_sponsor", "o:sb_intro", "o:sb_outro", "o:sb_interaction", "o:sb_selfpromo", "o:sb_music_offtopic", "o:sb_preview", "o:sb_filler"],
        "DeArrow": ["t:deArrow", "k:Что заменять", "o:thumbSource", "a:daStatus", "a:daAbout"],
        "О приложении": ["a:aboutInfo", "a:aboutSource", "a:aboutSmartTube", "a:aboutLicense"]
    })
    // A category of tick boxes, like SmartTube's appendCheckedCategory: one row in the group opens a page of boxes, each with
    // an optional explanation under it. Values live in the settings file under the key given here.
    readonly property var settingChecks: ({
        mark_sponsor: { label: "<font color='#00d400'>●</font> Спонсорский блок", def: true },
        mark_intro: { label: "<font color='#00ffff'>●</font> Вступление", def: true },
        mark_outro: { label: "<font color='#0202ed'>●</font> Заключительный экран/титры", def: true },
        mark_interaction: { label: "<font color='#cc00ff'>●</font> Напоминание о подписке", def: true },
        mark_selfpromo: { label: "<font color='#ffff00'>●</font> Самореклама", def: true },
        mark_music_offtopic: { label: "<font color='#ff9900'>●</font> Немузыкальная секция клипа", def: true },
        mark_preview: { label: "<font color='#008fd6'>●</font> Содержание предыдущего эпизода", def: true },
        mark_filler: { label: "<font color='#7300ff'>●</font> Отход от темы (оффтопик)", def: true },
        sbOnce: { label: "Не пропускать сегменты повторно", def: false },
        deArrowTitles: { label: "Названия от сообщества", def: true },
        deArrowThumbs: { label: "Миниатюры от сообщества", def: true },
        search_focus: { label: "Автофокусировка на результатах поиска", def: true, desc: "После Enter выбор сразу переходит на найденные видео" },
        sec_1: { label: "Главная", def: true }, sec_10: { label: "В эфире", def: true }, sec_11: { label: "Детям", def: true },
        sec_12: { label: "Спорт", def: true }, sec_13: { label: "Музыка", def: true }, sec_14: { label: "Каналы", def: true },
        sec_2: { label: "Подписки", def: true }, sec_4: { label: "История", def: true }, sec_5: { label: "Плейлисты", def: true },
        sec_15: { label: "Ваши видео", def: true },
        hideWatched_home: { label: "Скрывать просмотренные видео из Домашнего раздела", def: false, desc: "Применяется к спискам, загруженным после изменения" },
        hideWatched_subs: { label: "Скрывать просмотренные видео из Подписок", def: false, desc: "Применяется к спискам, загруженным после изменения" },
        hideStreams_subs: { label: "Скрывать прямые трансляции и анонсы из Подписок", def: false, desc: "Применяется к спискам, загруженным после изменения" },
        top_search: { label: "Поиск", def: true },
        top_account: { label: "Аккаунты", def: true },
        card_multiline: { label: "Несколько строк в заголовках", def: true },
        card_scroll: { label: "Прокручивать обрезанный заголовок", def: true },
        card_rounded: { label: "Скруглённые углы карточек", def: true },
        homeClock: { label: "Главная страница: часы в правом верхнем углу", def: true },
        time24: { label: "24 часа", def: true },
        btn_mute: { label: "Без звука", def: true },
        btn_chat: { label: "Чат/Комментарии", def: true },
        btn_info: { label: "Описание видео", def: true },
        btn_queue: { label: "Очередь воспроизведения", def: true },
        btn_channel: { label: "Открыть канал", def: true },
        btn_search: { label: "Поиск", def: true },
        btn_speed: { label: "Скорость видео", def: true },
        btn_subs: { label: "Субтитры", def: true },
        btn_like: { label: "Нравится", def: true },
        btn_dislike: { label: "Не нравится", def: true },
        btn_pladd: { label: "Добавить в плейлист", def: true },
        btn_pause: { label: "Воспроизведение/Пауза", def: true },
        btn_loop: { label: "Режим воспроизведения", def: true },
        btn_next: { label: "Следующее видео", def: true },
        btn_previous: { label: "Предыдущее видео", def: true },
        btn_hq: { label: "Расширенные настройки воспроизведения", def: true },
        showRemaining: { label: "Отображать оставшееся время в панели управления", def: true },
        showEnding: { label: "Отображать время окончания в панели управления", def: false },
        showClock: { label: "Отображать часы в панели управления", def: true },
        showTooltips: { label: "Показать подсказки для кнопок", def: true }
    })
    readonly property var settingChecklists: ({
        "Настроить кнопки плеера": ["btn_mute", "btn_chat", "btn_info", "btn_queue", "btn_channel", "btn_search", "btn_speed", "btn_subs",
                                    "btn_like", "btn_dislike", "btn_pladd", "btn_pause", "btn_loop", "btn_next", "btn_previous", "btn_hq"],
        "Настроить разделы": ["sec_1", "sec_10", "sec_11", "sec_12", "sec_13", "sec_14", "sec_2", "sec_4", "sec_5", "sec_15"],
        "Скрывать содержимое": ["hideWatched_home", "hideWatched_subs", "hideStreams_subs"],
        "Кнопки в верхней части главного окна": ["top_search", "top_account"],
        "Стиль карточек": ["card_multiline", "card_scroll", "card_rounded"],
        "Часы и формат времени": ["homeClock", "time24"],
        "Параметры поиска": ["search_focus"],
        "Цветовые метки на шкале прогресса": ["mark_sponsor", "mark_intro", "mark_outro", "mark_interaction", "mark_selfpromo", "mark_music_offtopic", "mark_preview", "mark_filler"],
        "Прочее (SponsorBlock)": ["sbOnce"],
        "Что заменять": ["deArrowTitles", "deArrowThumbs"],
        "Разное": ["showRemaining", "showEnding", "showClock", "showTooltips"]
    })
    function checkValue(key) {
        appSettings.revision // re-evaluates when a value changes
        const v = appSettings.value(key, settingChecks[key].def)
        return v === true || v === "true"
    }
    function checklistPage(name, cursor) {
        const items = []
        for (const key of settingChecklists[name]) {
            const c = settingChecks[key]
            items.push({ id: "cfg:x:" + key, label: c.label, desc: c.desc || "", check: root.checkValue(key), box: true })
        }
        return { title: name, key: "chk:" + name, items: items, cursor: cursor }
    }
    property int sleepMinutes: 0
    property real skipPromptTo: 0 // end of a SponsorBlock segment waiting for the viewer's OK
    function settingValue(key) {
        appSettings.revision // re-evaluates when a value changes
        if (key === "maxHeight") return appSettings.maxHeight
        if (key === "sleep") return root.sleepMinutes
        return appSettings.value(key, settingDefs[key].def)
    }
    function settingLabel(key) {
        const d = settingDefs[key], v = settingValue(key)
        for (const o of d.opts) if (String(o[0]) === String(v)) return o[1]
        return String(v)
    }
    function settingsGroupPage(name, cursor) {
        const items = []
        for (const entry of settingGroups[name] || []) {
            const kind = entry.charAt(0), key = entry.substring(2)
            if (kind === "a") items.push({ id: "cfg:a:" + key, label: settingActions[key].label, desc: settingActions[key].desc, value: "" })
            else if (kind === "g" || kind === "k") items.push({ id: "cfg:" + kind + ":" + key, label: key, value: "" })
            else if (kind === "o") items.push({ id: "cfg:o:" + key, label: settingDefs[key].label, value: settingLabel(key) })
            else items.push({ id: "cfg:t:" + key, label: settingToggles[key].label, value: appSettings[key] ? "Вкл." : "Выкл." })
        }
        return { title: name, key: name, items: items, cursor: cursor }
    }
    readonly property var settingActions: ({
        sbStatus: { label: "Проверить состояние сервера SponsorBlock", url: "https://status.sponsor.ajay.app" },
        sbAbout: { label: "О SponsorBlock", url: "https://sponsor.ajay.app" },
        daStatus: { label: "Проверить состояние сервера DeArrow", url: "https://status.dearrow.ajay.app" },
        daAbout: { label: "О DeArrow", url: "https://dearrow.ajay.app" },
        aboutInfo: { label: "Версия " + appSettings.version, text: "SingeeIcheTV " + appSettings.version + "\n\nArtic Fox Apps\nGPL-3.0-or-later\n\nОсновано на идеях SmartTube. SponsorBlock и DeArrow работают через сервисы sponsor.ajay.app и dearrow.ajay.app." },
        aboutSource: { label: "Исходный код", url: "https://github.com/alex-rek/SingeeIcheTV" },
        aboutSmartTube: { label: "SmartTube — проект, на идеях которого основано приложение", url: "https://github.com/yuliskov/SmartTube" },
        aboutLicense: { label: "Лицензия GPL-3.0-or-later", url: "https://www.gnu.org/licenses/gpl-3.0.html" },
        backup: { label: "Резервное копирование данных приложения", desc: "Настройки сохраняются в файл JSON рядом с файлом настроек. Вход в аккаунт в копию не попадает." },
        restore: { label: "Восстановить данные приложения", desc: "Берётся самая новая резервная копия из той же папки." }
    })
    function settingsOptionPage(key) {
        const d = settingDefs[key], v = settingValue(key), items = []
        for (const o of d.opts) items.push({ id: "cfg:c:" + key + ":" + o[0], label: o[1], check: String(o[0]) === String(v) })
        return { title: d.label, key: "opt:" + key, items: items }
    }
    function openSettingsGroup(name) { root.openPanel(settingsGroupPage(name, 0)) }
    function setSetting(key, v) {
        if (key === "maxHeight") appSettings.maxHeight = Number(v)
        else if (key === "sleep") { root.sleepMinutes = Number(v); sleepTimer.restart() }
        else appSettings.setValue(key, typeof settingDefs[key].def === "number" ? Number(v) : String(v))
        applyPlayerSettings()
    }
    function settingsChosen(id) {
        const parts = id.split(":")   // cfg : kind : key [: value]
        if (parts[1] === "g") pushPage(settingsGroupPage(parts.slice(2).join(":"), 0))
        else if (parts[1] === "k") pushPage(checklistPage(parts.slice(2).join(":"), 0))
        else if (parts[1] === "a") {
            const act = settingActions[parts[2]]
            if (act.url) { Qt.openUrlExternally(act.url); return }
            const text = act.text ? act.text : (parts[2] === "backup" ? appSettings.backupNow() : appSettings.restoreLatest())
            applyPlayerSettings()
            pushPage({ title: act.label, key: "act", text: text })
        }
        else if (parts[1] === "x") {
            appSettings.setValue(parts[2], !root.checkValue(parts[2]))
            const top = root.panelStack[root.panelStack.length - 1]
            const page = checklistPage(top.key.substring(4), sidePanel.cursorIndex)
            root.panelStack = root.panelStack.slice(0, -1).concat([page])
            sidePanel.page = page
        }
        else if (parts[1] === "o") pushPage(settingsOptionPage(parts[2]))
        else if (parts[1] === "t") {
            appSettings[parts[2]] = !appSettings[parts[2]]
            const top = root.panelStack[root.panelStack.length - 1]
            const page = settingsGroupPage(top.key, sidePanel.cursorIndex)
            root.panelStack = root.panelStack.slice(0, -1).concat([page])
            sidePanel.page = page
        } else if (parts[1] === "c") {
            setSetting(parts[2], parts.slice(3).join(":"))
            panelBack()
            const top = root.panelStack[root.panelStack.length - 1]
            if (top && top.key && settingGroups[top.key]) {   // refresh the group page that shows the new value
                const page = settingsGroupPage(top.key, sidePanel.cursorIndex)
                root.panelStack = root.panelStack.slice(0, -1).concat([page])
                sidePanel.page = page
            }
        }
    }
    // Settings that act on the running player.
    function applyPlayerSettings() {
        const st = String(settingValue("subStyle")).split("_")
        const color = st[0] === "yellow" ? "#ffff00" : (st[0] === "white" ? "#e0e0e0" : "#ffffff")
        const back = st[1] === "black" ? "#ff000000" : (st[1] === "semi" ? "#80000000" : "none")
        player.setOption("sub-color", color)
        player.setOption("sub-border-style", back === "none" ? "outline-and-shadow" : "background-box")
        if (back !== "none") player.setOption("sub-back-color", back)
        player.setOption("sub-scale", String(Number(settingValue("subScaleX"))))
        player.setOption("sub-pos", String(100 - Number(settingValue("subShift"))))
        sponsor.minLength = Number(settingValue("sbMin"))
        sponsor.skipOnce = root.checkValue("sbOnce")
        const acts = {}
        for (const c of sbCategories) acts[c] = String(settingValue("sb_" + c))
        sponsor.actions = acts
        resolver.setVideoPreset(root.qualityOverride > 0 ? "" : String(settingValue("videoPreset")))
        applyZoom()
        applyBuffer()
        player.setOption("volume-max", "300")
        player.setOption("volume", String(settingValue("volume")))
        player.setOption("audio-delay", String(settingValue("audioDelay")))
        player.setOption("video-scale-x", String(settingValue("pixelRatio")))
        hideTimer.interval = Number(settingValue("hideUi")) > 0 ? Number(settingValue("hideUi")) * 1000 : 3600000
    }

    function panelChosen(item) {
        const id = item.id
        if (id.startsWith("cfg:")) { settingsChosen(id); return }
        if (id === "quality") pushPage(qualityPage())
        else if (id === "speed") pushPage(speedPage())
        else if (id === "subs") pushPage(subsPage())
        else if (id === "lang") pushPage(languagePage())
        else if (id.startsWith("l:")) {
            root.setSetting("audioLang", id.substring(2)) // remembered for every following video
            root.audioItagOverride = 0 // an itag belongs to one language
            root.resumeAt = player.position
            resolver.resolve(root.currentId, root.maxHeightNow(), root.videoItagOverride, 0, id.substring(2))
            root.closePanel()
        }
        else if (id === "vfmt") pushPage(formatPage("v"))
        else if (id === "afmt") pushPage(formatPage("a"))
        else if (id.startsWith("f:")) {
            const parts = id.split(":")
            if (parts[1] === "v") root.videoItagOverride = Number(parts[2]); else root.audioItagOverride = Number(parts[2])
            root.resumeAt = player.position
            resolver.resolve(root.currentId, root.maxHeightNow(), root.videoItagOverride, root.audioItagOverride, root.audioLangPref)
            root.closePanel()
        }
        else if (id === "zoom") pushPage(zoomPage())
        else if (id === "buffer") pushPage(bufferPage())
        else if (id === "sleepopt") pushPage(settingsOptionPage("sleep"))
        else if (id.startsWith("z:")) { setSetting("zoom", id.substring(2)); panelBack() }
        else if (id.startsWith("b:")) { setSetting("buffer", id.substring(2)); panelBack() }
        else if (id.startsWith("q:")) {
            root.qualityOverride = parseInt(id.substring(2))
            resolver.setVideoPreset("")
            root.videoItagOverride = 0
            root.resumeAt = player.position
            resolver.resolve(root.currentId, root.qualityOverride, 0, root.audioItagOverride, root.audioLangPref)
            root.closePanel()
        } else if (id.startsWith("s:")) {
            root.speedPicked(parseFloat(id.substring(2)))
            root.closePanel()
        } else if (id === "sub:off") {
            player.disableSubtitles()
            root.closePanel()
        } else if (id.startsWith("sub:")) {
            const t = resolver.captionTracks[parseInt(id.substring(4))]
            player.addSubtitle(t.url, t.label, t.lang)
            root.closePanel()
        } else if (id.startsWith("v:")) {
            const vid = id.substring(2)
            root.closePanel()
            if (vid !== root.currentId) root.playVideo(vid, root.queueModel)
        } else if (id.startsWith("pl:")) {
            actions.addToPlaylist(id.substring(3), root.currentId)
            root.closePanel()
        }
    }

    function openPlaylistsPanel() {
        root.addingToPlaylist = true
        openPanel({ title: "Добавить в плейлист", items: [{ id: "none", label: "Загрузка…" }] })
        playlistFeed.load()
    }

    // Back pressed on the top level (nothing left to close): leave the app as the Settings say.
    property bool exitArmed: false
    Timer { id: exitTimer; interval: 2500; onTriggered: root.exitArmed = false }
    function backAtRoot() {
        const mode = String(settingValue("exitMode"))
        if (mode === "single") Qt.quit()
        else if (mode === "double") {
            if (exitArmed) Qt.quit()
            else { exitArmed = true; exitTimer.restart(); showToast("Нажмите «Назад» ещё раз, чтобы выйти") }
        }
    }

    // Back pressed inside a section's content: leave the app as the Settings say, or go up to the header when exiting is off.
    function backFromContent() {
        if (String(settingValue("exitMode")) === "none") header.forceActiveFocus()
        else backAtRoot()
    }

    function toggleFullscreen() {
        root.visibility = root.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen
    }

    function openSidebar() {
        sideList.currentIndex = root.sectionIndexOfTab(root.tab)
        sidebar.open = true
        sideList.forceActiveFocus()
    }
    function closeSidebar() {
        sidebar.open = false
        root.pages[root.tab].focusContent()
    }
    // Channel page (hidden tab 9): opened from the player; Esc returns to where it was opened from.
    property int channelReturnTab: 1
    function openChannel(channelId) {
        if (!channelId) return
        if (root.playing) root.stopPlayback()
        if (root.tab !== 9) root.channelReturnTab = root.tab
        channelPage.openBrowse(channelId)
        root.tab = 9
        channelPage.focusContent()
    }
    // Card with D-pad: the Menu key (or C) opens the uploader's channel; the id comes from the video's watch page.
    function openChannelOfVideo(videoId) {
        if (!videoId) return
        showToast("Открываю канал…")
        actions.findChannel(videoId)
    }
    function closeChannel() {
        root.tab = root.channelReturnTab
        root.pages[root.tab].focusContent()
    }

    function openSearch() {
        root.tab = 0
        searchPage.focusContent()
    }

    AuthController { id: account }
    ProfileController { id: profile; auth: account; Component.onCompleted: refresh() }

    Connections {
        target: account
        function onStateChanged() { resolver.warmUp(); profile.refresh() }
        function onAccountSwitched() { resolver.warmUp(); profile.refresh() }
    }

    // Direct stream URLs from InnerTube; yt-dlp (through mpv's ytdl hook) is only the fallback.
    SettingsController { id: appSettings }
    Binding { target: Loc; property: "language"; value: String(root.settingValue("language")) }
    Connections { target: Loc; function onLanguageChanged() { root.updateClock() } }
    Binding { target: CardStyle; property: "multiline"; value: root.checkValue("card_multiline") }
    Binding { target: CardStyle; property: "scrollTitle"; value: root.checkValue("card_scroll") }
    Binding { target: CardStyle; property: "rounded"; value: root.checkValue("card_rounded") }
    Binding { target: CardStyle; property: "thumbSource"; value: String(root.settingValue("thumbSource")) }
    Binding { target: CardStyle; property: "gridScale"; value: Number(root.settingValue("gridScale")) }
    Timer {
        id: sleepTimer
        interval: 60000; repeat: true; running: root.sleepMinutes > 0
        onTriggered: { root.sleepMinutes -= 1; if (root.sleepMinutes <= 0) { root.sleepMinutes = 0; if (root.playing) root.stopPlayback(); root.showToast("Таймер сна: воспроизведение остановлено") } }
    }

    CommentsController {
        id: comments
        auth: account
    }
    VideoActionsController {
        id: actions
        auth: account
        onSucceeded: (message) => root.showToast(message)
        onFailed: (message) => root.showToast(message)
        onChannelFound: (id) => root.openChannel(id)
    }
    FeedController {
        id: playlistFeed
        auth: account
        kind: FeedController.Playlists
        onBusyChanged: if (!busy && root.addingToPlaylist && root.panelOpen) {
            const page = root.playlistsPage()
            root.panelStack = [page]
            sidePanel.page = page
        }
    }

    RelatedController {
        id: related
        auth: account
        onLoaded: (id) => {
            if (id === root.currentId && root.queueModel === related.videos)
                root.queue = [id].concat(related.videos.videoIds())
        }
    }

    StreamResolver {
        id: resolver
        auth: account
        Component.onCompleted: warmUp()
        onResolved: (videoUrl, audioUrl, title) => {
            player.playStreams(videoUrl, audioUrl, title, root.resumeAt)
            root.resumeAt = 0
        }
        onTitleKnown: (title) => player.setTitle(title)
        onFailed: (message) => {
            console.warn("Stream resolver failed (" + message + "), falling back to yt-dlp")
            // HLS streams first: mpv cannot chunk the plain https ones, which YouTube answers with 403 beyond the first
            // megabytes. yt-dlp also picks the audio of the language chosen under "Язык видео" when the video has it.
            const h = "[height<=?1080]", noAv1 = "[vcodec!*=av01]"
            const al = root.audioLangPref.length > 0 ? "[language^=" + root.audioLangPref.split("-")[0] + "]" : ""
            player.setOption("ytdl-format",
                "bestvideo[protocol^=m3u8]" + h + "[vcodec^=avc1]+bestaudio[protocol^=m3u8]" + al
                + "/bestvideo[protocol^=m3u8]" + h + noAv1 + "+bestaudio[protocol^=m3u8]" + al
                + "/bestvideo" + h + noAv1 + "+bestaudio" + al
                + "/bestvideo" + h + noAv1 + "+bestaudio/best" + h)
            player.play("https://www.youtube.com/watch?v=" + root.currentId)
        }
    }

    SponsorBlockController {
        id: sponsor
        enabled: appSettings.sponsorBlock
        onSegmentEntered: (label, to, action) => {
            if (action === "confirm") {
                root.skipPromptTo = to
                skipToast.text = Loc.t("Пропустить «") + Loc.t(label) + Loc.t("»? Нажмите OK")
                skipToastTimer.restart()
                return
            }
            player.seekAbsolute(to)
            if (action === "notify") {
                skipToast.text = Loc.t("Пропущено: ") + Loc.t(label)
                skipToastTimer.restart()
            }
        }
    }
    onCurrentIdChanged: sponsor.load(currentId)

    MpvObject {
        id: player
        onPositionChanged: sponsor.check(position)
        anchors.fill: parent
        visible: root.playing
        onPlaybackFinished: root.playbackEnded()
    }

    SidePanel {
        id: sidePanel
        commentItems: comments.items
        commentsTotal: comments.total
        commentsStatus: root.commentsStatusText()
        onMoreRequested: comments.loadMore()
        z: 40
        open: root.panelOpen
        onChosen: (item) => root.panelChosen(item)
        onBackRequested: root.panelBack()
    }

    Rectangle {
        id: skipToastBox
        z: 50
        visible: skipToastTimer.running
        anchors { top: parent.top; topMargin: 60; horizontalCenter: parent.horizontalCenter }
        width: skipToast.implicitWidth + 48
        height: 52
        radius: 26
        color: "#cc000000"
        Text {
            id: skipToast
            anchors.centerIn: parent
            color: "white"
            font.pixelSize: 24
        }
        Timer { id: skipToastTimer; interval: 2500; onRunningChanged: if (!running) root.skipPromptTo = 0 }
    }

    // ---- Player overlay (D-pad / remote): SmartTube's layout, two button rows around the progress bar ----
    Item {
        id: playerKeys
        anchors.fill: parent
        visible: root.playing

        property bool uiVisible: true
        property bool loopOn: false
        property int zone: 1        // 0 = upper button row, 1 = progress bar (Left/Right seek), 2 = lower button row
        property int btn1: 0
        property int btn2: 0
        readonly property var speeds: [0.75, 1.0, 1.25, 1.5, 2.0]
        // "With confirmation" seeking: the bar moves to seekTarget and the video follows when OK is pressed.
        property real seekTarget: -1
        property bool seekWasPaused: false
        readonly property real shownPos: seekTarget >= 0 ? seekTarget : player.position
        function seekBy(sign) {
            const step = Number(root.settingValue("seekStep")) * sign
            const type = String(root.settingValue("seekType"))
            if (type === "regular") { player.seekRelative(step); return }
            if (seekTarget < 0) {
                seekTarget = player.position
                seekWasPaused = player.paused
                if (type === "pause" && !player.paused) player.togglePause()
            }
            seekTarget = Math.max(0, Math.min(player.duration > 0 ? player.duration : seekTarget + step, seekTarget + step))
        }
        function seekFinish(apply) {
            if (seekTarget < 0) return
            if (apply) player.seekAbsolute(seekTarget)
            seekTarget = -1
            if (String(root.settingValue("seekType")) === "pause" && !seekWasPaused && player.paused) player.togglePause()
        }
        function okHidden() {
            const mode = String(root.settingValue("okMode"))
            if (mode === "ui") showUi()
            else if (mode === "uiPause") { player.togglePause(); showUi() }
            else if (mode === "pause") player.togglePause()
            else { root.toggleSpeed(); showUi() }
        }

        // Same order and icons as SmartTube. Entries with on:false are not implemented yet: shown dimmed, skipped by focus.
        readonly property var row1: row1All.filter(b => root.checkValue("btn_" + b.act))
        readonly property var row2: row2All.filter(b => root.checkValue("btn_" + b.act))
        onRow1Changed: btn1 = Math.max(0, Math.min(btn1, row1.length - 1))
        onRow2Changed: btn2 = Math.max(0, Math.min(btn2, row2.length - 1))
        readonly property var row1All: [
            { icon: player.paused ? "lb_ic_play" : "lb_ic_pause", label: player.paused ? "Воспроизвести" : "Пауза", act: "pause", on: true },
            { icon: "lb_ic_skip_previous", label: root.hasPrevious ? "Предыдущее видео" : "Сначала", act: "previous", on: true },
            { icon: "lb_ic_skip_next", label: "Следующее видео", act: "next", on: root.hasNext },
            { icon: playerKeys.loopOn ? "action_mode_one" : "action_mode_none", label: playerKeys.loopOn ? "Повтор: одно видео" : "Повтор: выкл.", act: "loop", on: true },
            { icon: "action_video_speed", label: "Скорость: " + player.speed + "x", act: "speed", on: true },
            { icon: player.muted ? "action_sound_off" : "action_sound_on", label: player.muted ? "Включить звук" : "Без звука", act: "mute", on: true },
            { icon: "action_chat", label: "Комментарии", act: "chat", on: root.currentId.length > 0 },
            { icon: "action_search", label: "Поиск", act: "search", on: true }
        ]
        readonly property var row2All: [
            { icon: "lb_ic_hq", label: "Расширенные настройки воспроизведения", act: "hq", on: true },
            { icon: "action_channel", label: "Открыть канал", act: "channel", on: !!resolver.details.channelId },
            { icon: "lb_ic_thumb_up", label: root.likeState === 1 ? "Нравится ✓ (нажмите, чтобы убрать)" : "Нравится", act: "like", on: account.signedIn },
            { icon: "lb_ic_thumb_down", label: root.likeState === -1 ? "Не нравится ✓ (нажмите, чтобы убрать)" : "Не нравится", act: "dislike", on: account.signedIn },
            { icon: "lb_ic_cc", label: "Субтитры", act: "subs", on: true },
            { icon: "action_playlist_add", label: "Добавить в плейлист", act: "pladd", on: account.signedIn },
            { icon: "action_queue", label: "Очередь", act: "queue", on: root.queue.length > 1 },
            { icon: "action_info", label: "Описание видео", act: "info", on: true }
        ]

        function showUi() { uiVisible = true; hideTimer.restart() }

        function cycleSpeed() {
            var i = 1
            for (var k = 0; k < speeds.length; ++k)
                if (Math.abs(speeds[k] - player.speed) < 0.01) { i = k; break }
            root.speedPicked(speeds[(i + 1) % speeds.length])
        }

        function activate(act) {
            switch (act) {
            case "pause":   player.togglePause(); break
            case "previous":
                // Like a CD player: near the start go to the previous video, later just rewind this one.
                if (root.hasPrevious && player.position < 5) root.playQueued(-1)
                else player.seekAbsolute(0)
                break
            case "next":    root.playQueued(1); break
            case "loop":    loopOn = !loopOn; break
            case "speed":   cycleSpeed(); break
            case "mute":    player.toggleMute(); break
            case "subs":    root.openPanel(root.subsPage()); break
            case "hq":      root.openPanel(root.settingsPage()); break
            case "info":    root.openPanel(root.infoPage()); break
            case "queue":   root.openPanel(root.queuePage()); break
            case "pladd":   root.openPlaylistsPanel(); break
            case "chat":    root.openComments(); break
            case "channel": root.openChannel(resolver.details.channelId); break
            case "like":
                actions.rate(root.currentId, root.likeState === 1 ? "removelike" : "like")
                root.likeState = root.likeState === 1 ? 0 : 1
                break
            case "dislike":
                actions.rate(root.currentId, root.likeState === -1 ? "removelike" : "dislike")
                root.likeState = root.likeState === -1 ? 0 : -1
                break
            case "search":  root.stopPlayback(); root.openSearch(); break
            }
        }

        // Next enabled button in a row, or the same one when there is none.
        function step(row, from, dir) {
            var i = from + dir
            while (i >= 0 && i < row.length) {
                if (row[i].on) return i
                i += dir
            }
            return from
        }

        Timer {
            id: hideTimer
            interval: 5000
            onTriggered: {
                if (playerKeys.zone === 3 || playerKeys.seekTarget >= 0) { restart(); return } // browsing the cards or choosing a seek position: keep the panel
                playerKeys.uiVisible = false
                playerKeys.zone = 1
            }
        }

        Keys.onPressed: (event) => {
            var panelUp = uiVisible || player.paused
            switch (event.key) {
            case Qt.Key_Left:
                if (panelUp && zone === 0) btn1 = step(row1, btn1, -1)
                else if (panelUp && zone === 2) btn2 = step(row2, btn2, -1)
                else if (panelUp && zone === 3) cards.currentIndex = Math.max(0, cards.currentIndex - 1)
                else seekBy(-1)
                showUi(); break
            case Qt.Key_Right:
                if (panelUp && zone === 0) btn1 = step(row1, btn1, 1)
                else if (panelUp && zone === 2) btn2 = step(row2, btn2, 1)
                else if (panelUp && zone === 3) cards.currentIndex = Math.min(cards.count - 1, cards.currentIndex + 1)
                else seekBy(1)
                showUi(); break
            case Qt.Key_Up:
                // With the panel hidden, Up and Down only call it; the volume is left to the system.
                if (panelUp && zone > 0) zone = zone - 1
                showUi(); break
            case Qt.Key_Down:
                if (panelUp && zone < 2) zone = zone + 1
                else if (panelUp && zone === 2 && root.queueModel !== null && root.queueModel.size() > 0) {
                    // Down from the lower row lifts the cards of the section the video came from, like SmartTube.
                    cards.currentIndex = Math.max(0, root.queueModel.indexOfVideo(root.currentId) + 1)
                    zone = 3
                }
                showUi(); break
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space:
                if (root.skipPromptTo > 0) { player.seekAbsolute(root.skipPromptTo); root.skipPromptTo = 0; skipToastTimer.stop() }
                else if (!panelUp) okHidden()
                else if (zone === 0) { if (row1[btn1]) activate(row1[btn1].act); showUi() }
                else if (zone === 2) { if (row2[btn2]) activate(row2[btn2].act); showUi() }
                else if (zone === 3) {
                    const id = root.queueModel.videoIdAt(cards.currentIndex)
                    if (id.length > 0 && id !== root.currentId) root.playVideo(id, root.queueModel)
                    else showUi()
                }
                else if (seekTarget >= 0) { seekFinish(true); showUi() }
                else { player.togglePause(); showUi() }
                break
            case Qt.Key_F:      root.toggleFullscreen(); break
            case Qt.Key_Escape:
            case Qt.Key_Back:
                if (seekTarget >= 0) { seekFinish(false); showUi() }
                else if (uiVisible && zone !== 1) { zone = 1; showUi() }
                else root.stopPlayback()
                break
            default: return
            }
            event.accepted = true
        }

        Text {
            anchors.centerIn: parent
            visible: root.playing && player.duration <= 0
            text: Loc.t("Загрузка…")
            color: "#cccccc"
            font.pixelSize: 28
        }

        // Bottom panel: title, upper row, progress bar, lower row, times.
        Rectangle {
            id: panel
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom
                      bottomMargin: playerKeys.zone === 3 && playerKeys.uiVisible ? 230 : 0 }
            Behavior on anchors.bottomMargin { NumberAnimation { duration: 160; easing.type: Easing.OutQuad } }
            height: 380
            opacity: playerKeys.uiVisible || player.paused ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: 180 } }
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#00000000" }
                GradientStop { position: 0.5; color: "#99000000" }
                GradientStop { position: 1.0; color: "#f2000000" }
            }

            Text {
                anchors { left: parent.left; leftMargin: 76; right: parent.right; rightMargin: 76; bottom: row1Item.top; bottomMargin: 50 }
                text: player.mediaTitle
                color: "white"
                font.pixelSize: 38
                font.weight: Font.Light
                elide: Text.ElideRight
            }

            // One row of SmartTube action buttons.
            component ButtonRow: Row {
                id: rowRoot
                property var model: []
                property int rowZone: 0
                property int current: 0
                spacing: 16
                Repeater {
                    model: rowRoot.model
                    delegate: Item {
                        id: cell
                        required property int index
                        required property var modelData
                        readonly property bool sel: playerKeys.zone === rowRoot.rowZone && rowRoot.current === index && modelData.on
                        width: 62; height: 62

                        Rectangle {
                            anchors.fill: parent
                            radius: 31
                            color: "#66ffffff"
                            opacity: cell.sel ? 1 : 0
                            Behavior on opacity { NumberAnimation { duration: 90 } }
                        }
                        Image {
                            anchors.centerIn: parent
                            width: 36; height: 36
                            sourceSize: Qt.size(72, 72)
                            smooth: true
                            source: "icons/" + cell.modelData.icon + ".png"
                            opacity: cell.modelData.on ? 1 : 0.3
                        }
                        // Tooltip pill above the selected button.
                        Rectangle {
                            visible: cell.sel && root.checkValue("showTooltips")
                            anchors { left: parent.left; leftMargin: -20; bottom: parent.top; bottomMargin: 6 }
                            width: tip.width + 28; height: 34; radius: 17
                            color: "#e6555555"
                            Text { id: tip; anchors.centerIn: parent; text: Loc.t(cell.modelData.label); color: "white"; font.pixelSize: 17 }
                        }
                        TapHandler {
                            enabled: cell.modelData.on
                            onTapped: { rowRoot.current = cell.index; playerKeys.zone = rowRoot.rowZone
                                        playerKeys.activate(cell.modelData.act); playerKeys.showUi() }
                        }
                    }
                }
            }

            ButtonRow {
                id: row1Item
                anchors { left: parent.left; leftMargin: 70; bottom: bar.top; bottomMargin: 10 }
                model: playerKeys.row1
                rowZone: 0
                current: playerKeys.btn1
            }

            Column {
                anchors { right: parent.right; rightMargin: 76; bottom: bar.top; bottomMargin: 14 }
                spacing: 2
                Text { anchors.right: parent.right; color: "#bbbbbb"; font.pixelSize: 20; visible: root.checkValue("showClock"); text: root.clockDate + "  " + root.clockTime }
            }

            Rectangle {
                id: bar
                anchors { left: parent.left; right: parent.right; leftMargin: 76; rightMargin: 76; bottom: row2Item.top; bottomMargin: 10 }
                height: 7
                radius: 3
                color: "#808080"
                // SponsorBlock colour marks of the segments (Settings → SponsorBlock → Цветовые метки).
                Repeater {
                    model: appSettings.sponsorBlock && player.duration > 0 ? sponsor.segments : []
                    Rectangle {
                        required property var modelData
                        readonly property var colors: ({ sponsor: "#00d400", intro: "#00ffff", outro: "#0202ed", interaction: "#cc00ff",
                                                         selfpromo: "#ffff00", music_offtopic: "#ff9900", preview: "#008fd6", filler: "#7300ff" })
                        visible: root.checkValue("mark_" + modelData.category) && colors[modelData.category] !== undefined
                        x: Math.min(1, modelData.start / player.duration) * bar.width
                        width: Math.max(2, (Math.min(player.duration, modelData.end) - modelData.start) / player.duration * bar.width)
                        height: parent.height
                        color: colors[modelData.category] || "transparent"
                    }
                }
                Rectangle {
                    width: player.duration > 0 ? Math.min(1, playerKeys.shownPos / player.duration) * parent.width : 0
                    height: parent.height
                    radius: 3
                    color: "#ff2d2d"
                }
                Rectangle {
                    readonly property real big: playerKeys.zone === 1 ? 24 : 14
                    x: (player.duration > 0 ? Math.min(1, playerKeys.shownPos / player.duration) * bar.width : 0) - width / 2
                    anchors.verticalCenter: parent.verticalCenter
                    width: big; height: big; radius: big / 2
                    color: "white"
                }
            }

            ButtonRow {
                id: row2Item
                anchors { left: parent.left; leftMargin: 70; bottom: parent.bottom; bottomMargin: 26 }
                model: playerKeys.row2
                rowZone: 2
                current: playerKeys.btn2
            }

            Column {
                anchors { right: parent.right; rightMargin: 76; bottom: parent.bottom; bottomMargin: 28 }
                spacing: 2
                Text { anchors.right: parent.right; color: "#bbbbbb"; font.pixelSize: 20; visible: root.checkValue("showRemaining")
                       text: Loc.t("Осталось: ") + root.fmt(Math.max(0, player.duration - playerKeys.shownPos)) }
                Text { anchors.right: parent.right; color: "#bbbbbb"; font.pixelSize: 20; visible: root.checkValue("showEnding") && player.duration > 0
                       text: Loc.t("Закончится в ") + Qt.formatTime(new Date(Date.now() + Math.max(0, player.duration - playerKeys.shownPos) / Math.max(0.1, player.speed) * 1000), "HH:mm") }
                Text { anchors.right: parent.right; color: playerKeys.seekTarget >= 0 ? "#ffd54f" : "white"; font.pixelSize: 22
                       text: root.fmt(playerKeys.shownPos) + "  /  " + root.fmt(player.duration) }
            }
        }

        // Cards of the list the video came from; Down from the lower button row opens it, Enter plays a card.
        Rectangle {
            id: cardsStrip
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
            height: 230
            color: "#f2000000"
            visible: playerKeys.zone === 3 && playerKeys.uiVisible

            ListView {
                id: cards
                anchors { fill: parent; leftMargin: 60; rightMargin: 60; topMargin: 14; bottomMargin: 14 }
                orientation: ListView.Horizontal
                spacing: 16
                clip: true
                model: root.queueModel
                highlightMoveDuration: 90
                highlightRangeMode: ListView.ApplyRange
                delegate: Item {
                    id: card
                    required property int index
                    required property string title
                    required property string thumbnail
                    required property string videoId
                    required property string duration
                    readonly property bool sel: ListView.isCurrentItem && playerKeys.zone === 3
                    readonly property bool playingNow: videoId.length > 0 && videoId === root.currentId
                    width: 270; height: cards.height
                    Rectangle {
                        anchors.fill: parent
                        radius: 8
                        color: card.sel ? "#44ffffff" : "#22ffffff"
                        border.width: card.sel ? 3 : 0
                        border.color: "white"
                    }
                    Image {
                        id: thumb
                        x: 8; y: 8
                        width: parent.width - 16; height: 120
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                        source: card.thumbnail
                        sourceSize: Qt.size(width * 2, height * 2)
                        opacity: card.playingNow ? 0.45 : 1
                    }
                    Text {
                        visible: card.playingNow
                        anchors.centerIn: thumb
                        text: Loc.t("Сейчас играет")
                        color: "white"
                        font.pixelSize: 18
                    }
                    Text {
                        anchors { right: thumb.right; bottom: thumb.bottom; margins: 6 }
                        visible: card.duration.length > 0
                        text: card.duration
                        color: "white"
                        font.pixelSize: 15
                        style: Text.Outline
                        styleColor: "#000000"
                    }
                    Text {
                        x: 10; y: 134
                        width: parent.width - 20
                        height: parent.height - 140
                        text: card.title
                        color: "white"
                        font.pixelSize: 16
                        wrapMode: Text.Wrap
                        maximumLineCount: 3
                        elide: Text.ElideRight
                    }
                    TapHandler {
                        onTapped: {
                            if (card.videoId.length > 0 && !card.playingNow) root.playVideo(card.videoId, root.queueModel)
                        }
                    }
                }
            }
        }
    }

    // ---- Browse UI: header, content, sections panel ----
    Item {
        id: browse
        anchors.fill: parent
        visible: !root.playing

        // Content shifts right while the sections panel is open, like SmartTube.
        Item {
            id: contentShell
            anchors.fill: parent
            anchors.leftMargin: sidebar.open ? 340 : 0
            Behavior on anchors.leftMargin { NumberAnimation { duration: 150; easing.type: Easing.OutQuad } }

            // ---- Header: search, account, clock, logo ----
            FocusScope {
                id: header
                anchors { top: parent.top; left: parent.left; right: parent.right; topMargin: root.headerHidden ? -height : 0 }
                Behavior on anchors.topMargin { NumberAnimation { duration: 150; easing.type: Easing.OutQuad } }
                opacity: root.headerHidden ? 0 : 1
                Behavior on opacity { NumberAnimation { duration: 150 } }
                height: 112
                property int cur: 0 // 0 search, 1 account
                readonly property bool searchOn: root.checkValue("top_search")
                readonly property bool accountOn: root.checkValue("top_account")
                // The button that is really selected: a hidden one is skipped.
                readonly property int eff: (cur === 0 && !searchOn) ? 1 : ((cur === 1 && !accountOn) ? 0 : cur)

                Keys.onEscapePressed: root.backAtRoot()
                Keys.onBackPressed: root.backAtRoot()
                Keys.onLeftPressed: { if (eff === 0 || !searchOn) root.openSidebar(); else cur = 0 }
                Keys.onRightPressed: { if (accountOn) cur = 1 }
                Keys.onDownPressed: root.pages[root.tab].focusContent()
                Keys.onReturnPressed: { if (!searchOn && !accountOn) return; if (eff === 0) root.openSearch(); else { root.tab = 3; signInPage.focusContent() } }
                Keys.onEnterPressed: { if (!searchOn && !accountOn) return; if (eff === 0) root.openSearch(); else { root.tab = 3; signInPage.focusContent() } }

                Row {
                    x: 76
                    y: 36
                    spacing: 28

                    // Search button
                    Rectangle {
                        visible: header.searchOn
                        width: 68; height: 68; radius: 34
                        color: "#e52d27"
                        scale: header.activeFocus && header.eff === 0 && header.searchOn ? 1.12 : 1
                        border.width: header.activeFocus && header.eff === 0 && header.searchOn ? 3 : 0
                        border.color: "white"
                        Behavior on scale { NumberAnimation { duration: 100 } }
                        Rectangle {
                            x: 15; y: 14
                            width: 30; height: 30; radius: 15
                            color: "transparent"; border.width: 5; border.color: "white"
                        }
                        Rectangle {
                            x: 39; y: 38
                            width: 18; height: 5; radius: 2
                            color: "white"
                            rotation: 45
                            transformOrigin: Item.Left
                        }
                        TapHandler { onTapped: root.openSearch() }
                    }

                    // Account button: the account photo once it is known
                    Item {
                        visible: header.accountOn
                        width: 68; height: 68
                        scale: header.activeFocus && header.eff === 1 && header.accountOn ? 1.12 : 1
                        Behavior on scale { NumberAnimation { duration: 100 } }
                        Avatar {
                            anchors.fill: parent
                            source: profile.avatarUrl
                            signedIn: account.signedIn
                        }
                        Rectangle {
                            anchors.fill: parent
                            radius: width / 2
                            color: "transparent"
                            border.width: header.activeFocus && header.eff === 1 && header.accountOn ? 3 : 0
                            border.color: "white"
                        }
                        TapHandler { onTapped: { root.tab = 3; signInPage.focusContent() } }
                    }
                }

                // Clock + date
                Column {
                    id: clockBox
                    visible: root.checkValue("homeClock")
                    anchors { right: logo.left; rightMargin: 30; top: parent.top; topMargin: 42 }
                    spacing: 0
                    Text {
                        anchors.right: parent.right
                        text: root.clockTime
                        color: "white"
                        font.pixelSize: 38
                        font.bold: true
                    }
                    Text {
                        anchors.right: parent.right
                        text: root.clockDate
                        color: "white"
                        font.pixelSize: 15
                        font.bold: true
                    }
                }

                // Logo
                Image {
                    id: logo
                    anchors { right: parent.right; rightMargin: 60 }
                    y: clockBox.y + clockBox.height / 2 - height / 2 // on the clock's level
                    width: 72; height: 72
                    source: "icons/app_icon.png"
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }
            }

            // ---- Pages ----
            Item {
                anchors { top: header.bottom; left: parent.left; right: parent.right; bottom: parent.bottom
                          leftMargin: 56; rightMargin: 40 }

                Item {
                    anchors.fill: parent
                    visible: root.tab === 0
                    SearchPage {
                        id: searchPage
                        autoFocusResults: root.checkValue("search_focus")
                        anchors.fill: parent
                        onPlayRequested: (id, queue) => root.playVideo(id, queue)
                        onNavRequested: header.forceActiveFocus()
                        onSidebarRequested: root.openSidebar()
                    onChannelRequested: (id) => root.openChannelOfVideo(id)
                    }
                }
                HomePage {
                    id: homePage
                    anchors.fill: parent
                    visible: root.tab === 1
                    auth: account
                    active: root.tab === 1
                    signedOutTopicId: "FEtopics_news"
                    emptyText: "Нет новостей"
                    onPlayRequested: (id, queue) => root.playVideo(id, queue)
                    onNavRequested: header.forceActiveFocus()
                    onBackRequested: root.backFromContent()
                    onSidebarRequested: root.openSidebar()
                    onChannelRequested: (id) => root.openChannelOfVideo(id)
                }
                GridPage {
                    id: subsPage
                    anchors.fill: parent
                    visible: root.tab === 2
                    auth: account
                    active: root.tab === 2
                    kind: FeedController.Subscriptions
                    emptyText: "Нет видео"
                    signInText: "Войдите во вкладке «Аккаунт», чтобы видеть подписки"
                    onPlayRequested: (id, queue) => root.playVideo(id, queue)
                    onNavRequested: header.forceActiveFocus()
                    onBackRequested: root.backFromContent()
                    onSidebarRequested: root.openSidebar()
                    onChannelRequested: (id) => root.openChannelOfVideo(id)
                }
                GridPage {
                    id: historyPage
                    anchors.fill: parent
                    visible: root.tab === 4
                    auth: account
                    active: root.tab === 4
                    kind: FeedController.History
                    emptyText: "История просмотра пуста"
                    signInText: "Войдите во вкладке «Аккаунт», чтобы видеть историю"
                    onPlayRequested: (id, queue) => root.playVideo(id, queue)
                    onNavRequested: header.forceActiveFocus()
                    onBackRequested: root.backFromContent()
                    onSidebarRequested: root.openSidebar()
                    onChannelRequested: (id) => root.openChannelOfVideo(id)
                }
                GridPage {
                    id: playlistsPage
                    anchors.fill: parent
                    visible: root.tab === 5
                    auth: account
                    active: root.tab === 5
                    kind: FeedController.Playlists
                    emptyText: "Нет плейлистов"
                    signInText: "Войдите во вкладке «Аккаунт», чтобы видеть плейлисты"
                    onPlayRequested: (id, queue) => root.playVideo(id, queue)
                    onNavRequested: header.forceActiveFocus()
                    onBackRequested: root.backFromContent()
                    onSidebarRequested: root.openSidebar()
                    onChannelRequested: (id) => root.openChannelOfVideo(id)
                }
                HomePage {
                    id: livePage
                    anchors.fill: parent
                    visible: root.tab === 10
                    auth: account
                    active: root.tab === 10
                    topicId: "FEtopics_live"
                    emptyText: "Сейчас нет трансляций"
                    onPlayRequested: (id, queue) => root.playVideo(id, queue)
                    onNavRequested: header.forceActiveFocus()
                    onBackRequested: root.backFromContent()
                    onSidebarRequested: root.openSidebar()
                    onChannelRequested: (id) => root.openChannelOfVideo(id)
                }
                HomePage {
                    id: kidsPage
                    anchors.fill: parent
                    visible: root.tab === 11
                    auth: account
                    active: root.tab === 11
                    topicId: "kids"
                    emptyText: "Раздел «Детям» пуст"
                    onPlayRequested: (id, queue) => root.playVideo(id, queue)
                    onNavRequested: header.forceActiveFocus()
                    onBackRequested: root.backFromContent()
                    onSidebarRequested: root.openSidebar()
                    onChannelRequested: (id) => root.openChannelOfVideo(id)
                }
                HomePage {
                    id: sportsPage
                    anchors.fill: parent
                    visible: root.tab === 12
                    auth: account
                    active: root.tab === 12
                    topicId: "FEtopics_sports"
                    emptyText: "Нет спортивных видео"
                    onPlayRequested: (id, queue) => root.playVideo(id, queue)
                    onNavRequested: header.forceActiveFocus()
                    onBackRequested: root.backFromContent()
                    onSidebarRequested: root.openSidebar()
                    onChannelRequested: (id) => root.openChannelOfVideo(id)
                }
                HomePage {
                    id: musicPage
                    anchors.fill: parent
                    visible: root.tab === 13
                    auth: account
                    active: root.tab === 13
                    topicId: "FEtopics_music"
                    emptyText: "Нет музыкальных видео"
                    onPlayRequested: (id, queue) => root.playVideo(id, queue)
                    onNavRequested: header.forceActiveFocus()
                    onBackRequested: root.backFromContent()
                    onSidebarRequested: root.openSidebar()
                    onChannelRequested: (id) => root.openChannelOfVideo(id)
                }
                ChannelsPage {
                    id: channelsPage
                    anchors.fill: parent
                    visible: root.tab === 14
                    auth: account
                    active: root.tab === 14
                    onPlayRequested: (id, queue) => root.playVideo(id, queue)
                    onNavRequested: header.forceActiveFocus()
                    onBackRequested: root.backFromContent()
                    onSidebarRequested: root.openSidebar()
                    onChannelRequested: (id) => root.openChannelOfVideo(id)
                }
                GridPage {
                    id: myVideosPage
                    anchors.fill: parent
                    visible: root.tab === 15
                    auth: account
                    active: root.tab === 15
                    kind: FeedController.MyVideos
                    emptyText: "На вашем канале нет видео"
                    signInText: "Войдите во вкладке «Аккаунт», чтобы увидеть свои видео"
                    onPlayRequested: (id, queue) => root.playVideo(id, queue)
                    onNavRequested: header.forceActiveFocus()
                    onBackRequested: root.backFromContent()
                    onSidebarRequested: root.openSidebar()
                    onChannelRequested: (id) => root.openChannelOfVideo(id)
                }
                GridPage {
                    id: channelPage
                    anchors.fill: parent
                    visible: root.tab === 9
                    auth: account
                    active: root.tab === 9
                    emptyText: "На канале нет видео"
                    signInText: "Войдите во вкладке «Аккаунт», чтобы открыть канал"
                    onPlayRequested: (id, queue) => root.playVideo(id, queue)
                    onCloseRequested: root.closeChannel()
                    onSidebarRequested: root.openSidebar()
                    onChannelRequested: (id) => root.openChannelOfVideo(id)
                }
                SettingsPage {
                    id: settingsPage
                    anchors.fill: parent
                    visible: root.tab === 8
                    settings: appSettings
                    onNavRequested: header.forceActiveFocus()
                    onSidebarRequested: root.openSidebar()
                    onAccountsRequested: { root.tab = 3; signInPage.focusContent() }
                    onGroupRequested: (name) => root.openSettingsGroup(name)
                }
                SignInPage {
                    id: signInPage
                    profile: profile
                    anchors.fill: parent
                    visible: root.tab === 3
                    auth: account
                    onNavRequested: header.forceActiveFocus()
                    onSidebarRequested: root.openSidebar()
                }
            }
        }

        // ---- Sections panel (D-pad left from the leftmost column) ----
        FocusScope {
            id: sidebar
            property bool open: false
            width: Math.max(300, Math.min(360, parent.width * 0.27))
            height: parent.height
            x: open ? 0 : -width - 20
            visible: x > -width - 10
            Behavior on x { NumberAnimation { duration: 150; easing.type: Easing.OutQuad } }

            Rectangle { anchors.fill: parent; color: "#181818" }

            ListView {
                id: sideList
                anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter }
                height: Math.min(parent.height - 40, count * 64)
                focus: true
                model: root.sections
                keyNavigationEnabled: true
                highlightMoveDuration: 0
                clip: true

                onCurrentIndexChanged: {
                    if (sidebar.open && activeFocus && currentIndex >= 0)
                        root.tab = root.sections[currentIndex].tab
                }
                Keys.onRightPressed: root.closeSidebar()
                Keys.onReturnPressed: root.closeSidebar()
                Keys.onEnterPressed: root.closeSidebar()
                Keys.onEscapePressed: root.closeSidebar()
                Keys.onBackPressed: root.closeSidebar()

                delegate: Item {
                    id: sideItem
                    required property int index
                    required property var modelData
                    readonly property bool current: ListView.isCurrentItem
                    width: sideList.width
                    height: 64

                    Image {
                        x: 34
                        anchors.verticalCenter: parent.verticalCenter
                        width: sideItem.current ? 44 : 38
                        height: width
                        sourceSize: Qt.size(88, 88)
                        smooth: true
                        visible: !sideItem.modelData.glyph
                        source: sideItem.modelData.icon ? "icons/" + sideItem.modelData.icon + ".png" : ""
                        opacity: sideItem.current ? 1 : 0.55
                    }
                    CardGlyph {
                        x: 34 + (sideItem.current ? 4 : 7)
                        anchors.verticalCenter: parent.verticalCenter
                        width: sideItem.current ? 34 : 28
                        height: width
                        visible: !!sideItem.modelData.glyph
                        kind: sideItem.modelData.glyph || "live"
                        opacity: sideItem.current ? 1 : 0.55
                    }
                    Text {
                        x: sideItem.current ? 96 : 88
                        anchors.verticalCenter: parent.verticalCenter
                        text: Loc.t(sideItem.modelData.name)
                        color: sideItem.current ? "white" : "#8c8c8c"
                        font.pixelSize: sideItem.current ? 32 : 28
                    }
                    TapHandler { onTapped: { root.tab = sideItem.modelData.tab; root.closeSidebar() } }
                }
            }
        }
    }

    Timer {
        id: startTimer
        interval: 800
        onTriggered: {
            // A YouTube link or bare video id goes through the resolver; any other URL plays as given.
            var m = /^(?:https?:\/\/(?:www\.|m\.)?(?:youtube\.com\/watch\?(?:.*&)?v=|youtu\.be\/))?([\w-]{11})(?:[&?].*)?$/.exec(startUrl)
            if (m) { root.currentId = m[1]; root.useRelated(m[1]); resolver.resolve(m[1], root.maxHeightNow(), 0, 0, root.audioLangPref) }
            else player.play(startUrl)
        }
    }

    Shortcut {
        sequence: "F11"
        enabled: !root.playing
        onActivated: root.toggleFullscreen()
    }

    Component.onCompleted: {
        applyPlayerSettings()
        const section = Number(root.settingValue("startSection"))
        if (startUrl.length === 0 && [1, 2, 4, 5, 6, 7].includes(section)) root.tab = section
        if (startUrl.length > 0) {
            // Starting right at window creation leaves the video black on some GL stacks;
            // give the window a moment to be exposed first.
            root.playing = true
            playerKeys.showUi()
            playerKeys.forceActiveFocus()
            startTimer.start()
        } else {
            header.forceActiveFocus()
        }
    }
}
