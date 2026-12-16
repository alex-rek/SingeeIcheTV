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
    readonly property var sections: [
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
        clockTime = Qt.formatTime(d, "h:mm")
        clockDate = d.toLocaleDateString(Qt.locale("ru_RU"), "ddd d MMM")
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
        player.setSpeed(Number(root.settingValue("defaultSpeed")))
        resolver.resolve(videoId, root.maxHeightNow(), 0, 0, root.audioLangPref)
        playerKeys.zone = 1
        playerKeys.btn1 = 0
        playerKeys.btn2 = 0
        playerKeys.loopOn = false
        playerKeys.showUi()
        playerKeys.forceActiveFocus()
    }

    // The video played to its end: do what the Playback mode setting says (the repeat button overrides it).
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
    function showToast(text) { skipToast.text = text; skipToastTimer.restart() }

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
    readonly property var zoomModes: [["default", "По умолчанию"], ["fill", "По высоте и ширине (обрезать)"], ["stretch", "Растянуть"],
                                      ["110", "110%"], ["125", "125%"], ["150", "150%"], ["200", "200%"]]
    readonly property var bufferModes: [["50", "Низкий"], ["100", "Средний"], ["200", "Высокий"], ["400", "Самый высокий"]]
    property string zoomMode: "default"
    property string bufferMode: "50"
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
        player.setOption("keepaspect", zoomMode === "stretch" ? "no" : "yes")
        player.setOption("panscan", zoomMode === "fill" ? "1.0" : "0")
        const pct = Number(zoomMode)
        player.setOption("video-zoom", pct > 0 ? String(Math.log(pct / 100) / Math.LN2) : "0")
    }
    function applyBuffer() { player.setOption("demuxer-max-bytes", bufferMode + "MiB") }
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
        for (const s of [0.5, 0.75, 1.0, 1.25, 1.5, 1.75, 2.0])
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
        if (d.views) head += Number(d.views).toLocaleString(Qt.locale("ru_RU"), "f", 0) + " просмотров\n"
        return { title: "Описание", text: head + "\n" + (d.description || "Описания нет.") }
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
    readonly property var settingDefs: ({
        startSection: { label: "Загружаться в раздел", def: 1,
            opts: [[1, "Главная"], [2, "Подписки"], [4, "История"], [5, "Плейлисты"], [6, "Смотреть позже"], [7, "Понравившиеся"]] },
        afterEnd: { label: "Режим воспроизведения", def: "close",
            opts: [["next", "Воспроизводить видео непрерывно"], ["repeat", "Повторять текущее видео"], ["shuffle", "Перемешивать любой плейлист"],
                   ["playlist", "Воспроизводить непрерывно только видео из плейлиста"], ["reverse", "Воспроизвести плейлист или видео с канала в обратном порядке"],
                   ["pause", "Ставить воспроизведение на паузу после каждого видео"], ["close", "Завершать воспроизведение после одного видео"]] },
        exitMode: { label: "Выход из приложения", def: "double",
            opts: [["none", "Не выходить"], ["double", "Двойное назад"], ["single", "Одинарное назад"]] },
        sb_sponsor: { label: "Спонсорский блок", def: "notify", opts: root.sbActionOpts },
        sb_intro: { label: "Вступление", def: "notify", opts: root.sbActionOpts },
        sb_outro: { label: "Заключительный экран/титры", def: "notify", opts: root.sbActionOpts },
        sb_interaction: { label: "Напоминание о подписке", def: "notify", opts: root.sbActionOpts },
        sb_selfpromo: { label: "Самореклама", def: "notify", opts: root.sbActionOpts },
        sb_music_offtopic: { label: "Немузыкальная секция клипа", def: "none", opts: root.sbActionOpts },
        sb_preview: { label: "Содержание предыдущего эпизода", def: "none", opts: root.sbActionOpts },
        sb_filler: { label: "Отход от темы (оффтопик)", def: "none", opts: root.sbActionOpts },
        defaultSpeed: { label: "Скорость по умолчанию", def: 1,
            opts: [[0.5, "0.5x"], [0.75, "0.75x"], [1, "1x"], [1.25, "1.25x"], [1.5, "1.5x"], [2, "2x"]] },
        hideUi: { label: "Скрывать интерфейс", def: 5,
            opts: [[3, "Через 3 с"], [5, "Через 5 с"], [10, "Через 10 с"], [20, "Через 20 с"], [0, "Не скрывать"]] },
        seekStep: { label: "Интервал перемотки", def: 10,
            opts: [[5, "5 с"], [10, "10 с"], [15, "15 с"], [30, "30 с"], [60, "1 мин"]] },
        sleep: { label: "Таймер сна", def: 0,
            opts: [[0, "Выключен"], [15, "15 минут"], [30, "30 минут"], [60, "1 час"], [90, "1,5 часа"], [120, "2 часа"]] },
        maxHeight: { label: "Максимальное качество", def: 1080,
            opts: [[360, "360p"], [480, "480p"], [720, "720p"], [1080, "1080p"], [1440, "1440p"], [2160, "2160p"]] },
        subColor: { label: "Цвет текста", def: "#ffffff",
            opts: [["#ffffff", "Белый"], ["#ffff00", "Жёлтый"], ["#00ff00", "Зелёный"], ["#00ffff", "Голубой"], ["#ff69b4", "Розовый"], ["#ff4040", "Красный"], ["#aaaaaa", "Серый"]] },
        subBack: { label: "Подложка", def: "none",
            opts: [["none", "Нет"], ["#80000000", "Чёрная полупрозрачная"], ["#e6000000", "Чёрная"], ["#80ffffff", "Белая полупрозрачная"], ["#99000080", "Синяя полупрозрачная"]] },
        subScale: { label: "Масштаб субтитров", def: 100,
            opts: [[50, "50%"], [75, "75%"], [100, "100%"], [125, "125%"], [150, "150%"], [200, "200%"]] },
        subPos: { label: "Нижний сдвиг субтитров", def: 100,
            opts: [[100, "Нет"], [95, "Небольшой"], [90, "Средний"], [85, "Большой"]] },
        audioLang: { label: "Язык видео", def: "",
            opts: [["", "По умолчанию"], ["ru", "Русский"], ["en", "Английский"], ["uk", "Украинский"], ["be", "Белорусский"],
                   ["kk", "Казахский"], ["de", "Немецкий"], ["fr", "Французский"], ["es", "Испанский"], ["it", "Итальянский"], ["pt", "Португальский"],
                   ["pl", "Польский"], ["tr", "Турецкий"], ["ar", "Арабский"], ["hi", "Хинди"], ["bn", "Бенгальский"], ["id", "Индонезийский"],
                   ["ja", "Японский"], ["ko", "Корейский"], ["zh", "Китайский"]] },
        sbMin: { label: "Короткие сегменты", def: 0,
            opts: [[0, "Не игнорировать"], [1, "Короче 1 с"], [3, "Короче 3 с"], [5, "Короче 5 с"], [10, "Короче 10 с"]] }
    })
    readonly property var settingToggles: ({
        startFullscreen: { label: "Запускать на весь экран", note: "Действует после перезапуска." },
        hardwareDecoding: { label: "Аппаратное декодирование", note: "Выключите, если видео чёрное или идёт рывками. Действует после перезапуска." },
        sponsorBlock: { label: "Включить SponsorBlock", note: "" },
        deArrow: { label: "Честные названия и превью (DeArrow)", note: "" }
    })
    readonly property var settingGroups: ({
        "Общие": ["o:startSection", "o:exitMode", "t:startFullscreen", "t:hardwareDecoding"],
        "Плеер": ["o:afterEnd", "o:maxHeight", "o:defaultSpeed", "o:hideUi", "o:seekStep", "o:audioLang", "o:sleep"],
        "Субтитры": ["o:subColor", "o:subBack", "o:subScale", "o:subPos"],
        "SponsorBlock": ["t:sponsorBlock", "g:Выбрать действие", "o:sbMin"],
        "Выбрать действие": ["o:sb_sponsor", "o:sb_intro", "o:sb_outro", "o:sb_interaction", "o:sb_selfpromo", "o:sb_music_offtopic", "o:sb_preview", "o:sb_filler"],
        "DeArrow": ["t:deArrow"]
    })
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
        if (name === "О программе")
            return { title: name, key: name, text: "SingeeIcheTV " + appSettings.version + "\n\nArtic Fox Apps\nGPL-3.0-or-later\n\nОсновано на идеях SmartTube. SponsorBlock и DeArrow работают через сервис sponsor.ajay.app." }
        const items = []
        for (const entry of settingGroups[name] || []) {
            const kind = entry.charAt(0), key = entry.substring(2)
            if (kind === "g") items.push({ id: "cfg:g:" + key, label: key, value: "" })
            else if (kind === "o") items.push({ id: "cfg:o:" + key, label: settingDefs[key].label, value: settingLabel(key) })
            else items.push({ id: "cfg:t:" + key, label: settingToggles[key].label, value: appSettings[key] ? "Вкл." : "Выкл." })
        }
        return { title: name, key: name, items: items, cursor: cursor }
    }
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
        player.setOption("sub-color", String(settingValue("subColor")))
        const back = String(settingValue("subBack"))
        player.setOption("sub-border-style", back === "none" ? "outline-and-shadow" : "background-box")
        if (back !== "none") player.setOption("sub-back-color", back)
        player.setOption("sub-scale", String(Number(settingValue("subScale")) / 100))
        player.setOption("sub-pos", String(settingValue("subPos")))
        sponsor.minLength = Number(settingValue("sbMin"))
        const acts = {}
        for (const c of sbCategories) acts[c] = String(settingValue("sb_" + c))
        sponsor.actions = acts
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
        else if (id.startsWith("z:")) { zoomMode = id.substring(2); applyZoom(); panelBack() }
        else if (id.startsWith("b:")) { bufferMode = id.substring(2); applyBuffer(); panelBack() }
        else if (id.startsWith("q:")) {
            root.qualityOverride = parseInt(id.substring(2))
            root.videoItagOverride = 0
            root.resumeAt = player.position
            resolver.resolve(root.currentId, root.qualityOverride, 0, root.audioItagOverride, root.audioLangPref)
            root.closePanel()
        } else if (id.startsWith("s:")) {
            player.setSpeed(parseFloat(id.substring(2)))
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
                skipToast.text = "Пропустить «" + label + "»? Нажмите OK"
                skipToastTimer.restart()
                return
            }
            player.seekAbsolute(to)
            if (action === "notify") {
                skipToast.text = "Пропущено: " + label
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
        property bool volumeShown: false
        property bool loopOn: false
        property int zone: 1        // 0 = upper button row, 1 = progress bar (Left/Right seek), 2 = lower button row
        property int btn1: 0
        property int btn2: 0
        readonly property var speeds: [0.75, 1.0, 1.25, 1.5, 2.0]

        // Same order and icons as SmartTube. Entries with on:false are not implemented yet: shown dimmed, skipped by focus.
        readonly property var row1: [
            { icon: player.paused ? "lb_ic_play" : "lb_ic_pause", label: player.paused ? "Воспроизвести" : "Пауза", act: "pause", on: true },
            { icon: "lb_ic_skip_previous", label: root.hasPrevious ? "Предыдущее видео" : "Сначала", act: "previous", on: true },
            { icon: "lb_ic_skip_next", label: "Следующее видео", act: "next", on: root.hasNext },
            { icon: playerKeys.loopOn ? "action_mode_one" : "action_mode_none", label: playerKeys.loopOn ? "Повтор: одно видео" : "Повтор: выкл.", act: "loop", on: true },
            { icon: "action_video_speed", label: "Скорость: " + player.speed + "x", act: "speed", on: true },
            { icon: player.muted ? "action_sound_off" : "action_sound_on", label: player.muted ? "Включить звук" : "Без звука", act: "mute", on: true },
            { icon: "action_chat", label: "Комментарии", act: "chat", on: root.currentId.length > 0 },
            { icon: "action_search", label: "Поиск", act: "search", on: true }
        ]
        readonly property var row2: [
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
        function showVolume() { volumeShown = true; volumeTimer.restart() }
        function bumpVolume(delta) { player.addVolume(delta); showVolume() }

        function cycleSpeed() {
            var i = 1
            for (var k = 0; k < speeds.length; ++k)
                if (Math.abs(speeds[k] - player.speed) < 0.01) { i = k; break }
            player.setSpeed(speeds[(i + 1) % speeds.length])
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
                if (playerKeys.zone === 3) { restart(); return } // browsing the cards: keep the panel
                playerKeys.uiVisible = false
                playerKeys.zone = 1
            }
        }
        Timer { id: volumeTimer; interval: 1500; onTriggered: playerKeys.volumeShown = false }

        Keys.onPressed: (event) => {
            var panelUp = uiVisible || player.paused
            switch (event.key) {
            case Qt.Key_Left:
                if (panelUp && zone === 0) btn1 = step(row1, btn1, -1)
                else if (panelUp && zone === 2) btn2 = step(row2, btn2, -1)
                else if (panelUp && zone === 3) cards.currentIndex = Math.max(0, cards.currentIndex - 1)
                else player.seekRelative(-Number(root.settingValue("seekStep")))
                showUi(); break
            case Qt.Key_Right:
                if (panelUp && zone === 0) btn1 = step(row1, btn1, 1)
                else if (panelUp && zone === 2) btn2 = step(row2, btn2, 1)
                else if (panelUp && zone === 3) cards.currentIndex = Math.min(cards.count - 1, cards.currentIndex + 1)
                else player.seekRelative(Number(root.settingValue("seekStep")))
                showUi(); break
            case Qt.Key_Up:
                if (!panelUp || zone === 0) bumpVolume(5)
                else { zone = zone - 1; showUi() }
                break
            case Qt.Key_Down:
                if (!panelUp) bumpVolume(-5)
                else if (zone < 2) { zone = zone + 1; showUi() }
                else if (zone === 2 && root.queueModel !== null && root.queueModel.size() > 0) {
                    // Down from the lower row lifts the cards of the section the video came from, like SmartTube.
                    cards.currentIndex = Math.max(0, root.queueModel.indexOfVideo(root.currentId) + 1)
                    zone = 3; showUi()
                }
                else showUi()
                break
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space:
                if (root.skipPromptTo > 0) { player.seekAbsolute(root.skipPromptTo); root.skipPromptTo = 0; skipToastTimer.stop() }
                else if (!panelUp) showUi()
                else if (zone === 0) { activate(row1[btn1].act); showUi() }
                else if (zone === 2) { activate(row2[btn2].act); showUi() }
                else if (zone === 3) {
                    const id = root.queueModel.videoIdAt(cards.currentIndex)
                    if (id.length > 0 && id !== root.currentId) root.playVideo(id, root.queueModel)
                    else showUi()
                }
                else { player.togglePause(); showUi() }
                break
            case Qt.Key_F:      root.toggleFullscreen(); break
            case Qt.Key_Escape:
            case Qt.Key_Back:
                if (uiVisible && zone !== 1) { zone = 1; showUi() }
                else root.stopPlayback()
                break
            default: return
            }
            event.accepted = true
        }

        Text {
            anchors.centerIn: parent
            visible: root.playing && player.duration <= 0
            text: "Загрузка…"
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
                            visible: cell.sel
                            anchors { left: parent.left; leftMargin: -20; bottom: parent.top; bottomMargin: 6 }
                            width: tip.width + 28; height: 34; radius: 17
                            color: "#e6555555"
                            Text { id: tip; anchors.centerIn: parent; text: cell.modelData.label; color: "white"; font.pixelSize: 17 }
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
                Text { anchors.right: parent.right; color: "#bbbbbb"; font.pixelSize: 20; text: root.clockDate + "  " + root.clockTime }
            }

            Rectangle {
                id: bar
                anchors { left: parent.left; right: parent.right; leftMargin: 76; rightMargin: 76; bottom: row2Item.top; bottomMargin: 10 }
                height: 7
                radius: 3
                color: "#808080"
                Rectangle {
                    width: player.duration > 0 ? Math.min(1, player.position / player.duration) * parent.width : 0
                    height: parent.height
                    radius: 3
                    color: "#ff2d2d"
                }
                Rectangle {
                    readonly property real big: playerKeys.zone === 1 ? 24 : 14
                    x: (player.duration > 0 ? Math.min(1, player.position / player.duration) * bar.width : 0) - width / 2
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
                Text { anchors.right: parent.right; color: "#bbbbbb"; font.pixelSize: 20
                       text: "Осталось: " + root.fmt(Math.max(0, player.duration - player.position)) }
                Text { anchors.right: parent.right; color: "white"; font.pixelSize: 22
                       text: root.fmt(player.position) + "  /  " + root.fmt(player.duration) }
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
                        text: "Сейчас играет"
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

        // Vertical volume slider on the right edge.
        Rectangle {
            anchors { right: parent.right; rightMargin: 24; verticalCenter: parent.verticalCenter }
            width: 56
            height: 360
            radius: 28
            color: "#d9202225"
            opacity: playerKeys.volumeShown ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: 150 } }

            readonly property real frac: Math.max(0, Math.min(1, player.volume / 100))

            Text {
                anchors { top: parent.top; topMargin: 14; horizontalCenter: parent.horizontalCenter }
                color: "white"
                font.pixelSize: 20
                text: Math.round(parent.frac * 15)
            }
            Rectangle {
                anchors { top: parent.top; topMargin: 64; bottom: parent.bottom; bottomMargin: 64; horizontalCenter: parent.horizontalCenter }
                width: 4
                color: "#555a60"
                Rectangle {
                    anchors { bottom: parent.bottom; left: parent.left; right: parent.right }
                    height: parent.height * parent.parent.frac
                    color: "white"
                }
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height * (1 - parent.parent.frac) - 11
                    width: 22; height: 22; radius: 11
                    color: "white"
                }
            }
            Image {
                anchors { bottom: parent.bottom; bottomMargin: 12; horizontalCenter: parent.horizontalCenter }
                width: 30; height: 30
                sourceSize: Qt.size(60, 60)
                source: "icons/" + (player.muted || player.volume === 0 ? "action_sound_off" : "action_sound_on") + ".png"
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

                Keys.onEscapePressed: root.backAtRoot()
                Keys.onBackPressed: root.backAtRoot()
                Keys.onLeftPressed: { if (cur === 0) root.openSidebar(); else cur = 0 }
                Keys.onRightPressed: cur = 1
                Keys.onDownPressed: root.pages[root.tab].focusContent()
                Keys.onReturnPressed: { if (cur === 0) root.openSearch(); else { root.tab = 3; signInPage.focusContent() } }
                Keys.onEnterPressed: { if (cur === 0) root.openSearch(); else { root.tab = 3; signInPage.focusContent() } }

                Row {
                    x: 76
                    y: 36
                    spacing: 28

                    // Search button
                    Rectangle {
                        width: 68; height: 68; radius: 34
                        color: "#e52d27"
                        scale: header.activeFocus && header.cur === 0 ? 1.12 : 1
                        border.width: header.activeFocus && header.cur === 0 ? 3 : 0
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
                        width: 68; height: 68
                        scale: header.activeFocus && header.cur === 1 ? 1.12 : 1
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
                            border.width: header.activeFocus && header.cur === 1 ? 3 : 0
                            border.color: "white"
                        }
                        TapHandler { onTapped: { root.tab = 3; signInPage.focusContent() } }
                    }
                }

                // Clock + date
                Column {
                    id: clockBox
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
                        text: sideItem.modelData.name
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
