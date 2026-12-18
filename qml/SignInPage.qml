// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import SingeeIcheTV

FocusScope {
    id: page

    required property AuthController auth
    property QtObject profile: null // ProfileController: name and photo of the signed-in account

    signal navRequested()
    signal sidebarRequested()

    function focusContent() { if (auth.signedIn) acctList.forceActiveFocus(); else button.forceActiveFocus() }
    Connections {
        target: page.auth
        function onStateChanged() { if (page.activeFocus || acctList.activeFocus || button.activeFocus) page.focusContent() }
    }

    readonly property bool waiting: auth.state === AuthController.WaitingForUser
    readonly property bool busy: auth.state === AuthController.Starting

    Column {
        visible: !page.auth.signedIn
        anchors.centerIn: parent
        width: parent.width * 0.8
        spacing: 24

        Item {
            visible: page.auth.signedIn
            width: parent.width
            height: visible ? 128 : 0
            Avatar {
                anchors.centerIn: parent
                width: 120; height: 120
                source: page.profile ? page.profile.avatarUrl : ""
                signedIn: true
            }
        }

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            color: "white"
            font.pixelSize: 30
            font.bold: true
            text: page.auth.signedIn ? (page.profile && page.profile.name.length > 0 ? Loc.t("Вы вошли как ") + page.profile.name : Loc.t("Вы вошли в аккаунт"))
                : page.waiting ? Loc.t("Откройте эту страницу на телефоне или компьютере")
                : Loc.t("Вход в YouTube")
        }

        Text {
            visible: page.waiting
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            color: "#3ea6ff"
            font.pixelSize: 28
            text: page.auth.verificationUrl
        }

        Text {
            visible: page.waiting
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            color: "white"
            font.pixelSize: 64
            font.bold: true
            font.letterSpacing: 4
            text: page.auth.userCode
        }

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            color: page.auth.state === AuthController.Failed ? "#ff6b6b" : "#aaaaaa"
            font.pixelSize: 20
            text: page.auth.state === AuthController.Failed ? page.auth.error
                : page.waiting ? Loc.t("Введите там код и подтвердите. Эта страница продолжит сама.")
                : page.busy ? Loc.t("Связываемся с YouTube…")
                : page.auth.signedIn ? Loc.t("Главная, подписки и библиотека теперь доступны.")
                : Loc.t("SingeeIcheTV входит по коду, как приложение YouTube для телевизора. Пароль Google здесь не вводится.")
        }

        Rectangle {
            id: button
            anchors.horizontalCenter: parent.horizontalCenter
            width: 320
            height: 56
            radius: 8
            color: "#272727"
            border.width: activeFocus ? 3 : 0
            border.color: "#3ea6ff"
            focus: true
            activeFocusOnTab: true

            Text {
                anchors.centerIn: parent
                color: "white"
                font.pixelSize: 22
                text: page.auth.signedIn ? Loc.t("Выйти")
                    : page.waiting || page.busy ? Loc.t("Отмена")
                    : page.auth.state === AuthController.Failed ? Loc.t("Повторить")
                    : Loc.t("Войти")
            }

            function act() {
                if (page.auth.signedIn) page.auth.signOut()
                else if (page.waiting || page.busy) page.auth.cancel()
                else page.auth.start()
            }

            Keys.onReturnPressed: act()
            Keys.onEnterPressed: act()
            Keys.onSpacePressed: act()
            Keys.onUpPressed: page.navRequested()
            Keys.onLeftPressed: page.sidebarRequested()
            Keys.onEscapePressed: page.navRequested()
            TapHandler { onTapped: button.act() }
        }
    }

    // ---- Signed in: the saved accounts, "add account" and "sign out" ----
    readonly property var rows: {
        var list = []
        const accounts = auth.accounts
        for (var i = 0; i < accounts.length; ++i) {
            const a = accounts[i]
            if (a.channels.length < 2) {
                list.push({ kind: "account", id: a.id, pageId: "", name: a.name, avatarUrl: a.avatarUrl, active: a.active })
                continue
            }
            // A Google account with brand channels: every channel is a row of its own.
            for (var j = 0; j < a.channels.length; ++j) {
                const ch = a.channels[j]
                list.push({ kind: "account", id: a.id, pageId: ch.pageId, name: ch.name, avatarUrl: ch.avatarUrl,
                            active: a.active && ch.active })
            }
        }
        list.push({ kind: "add" })
        list.push({ kind: "signout" })
        return list
    }

    ListView {
        id: acctList
        visible: page.auth.signedIn
        anchors { top: parent.top; topMargin: 8; bottom: parent.bottom; horizontalCenter: parent.horizontalCenter }
        width: Math.min(720, parent.width * 0.9)
        clip: true
        spacing: 8
        model: page.rows
        keyNavigationEnabled: true
        highlightMoveDuration: 0
        header: Text {
            width: acctList.width
            height: 64
            verticalAlignment: Text.AlignVCenter
            color: "white"
            font.pixelSize: 30
            font.bold: true
            text: Loc.t("Аккаунты")
        }

        Keys.onUpPressed: (event) => {
            if (currentIndex <= 0) page.navRequested()
            else event.accepted = false
        }
        Keys.onLeftPressed: page.sidebarRequested()
        Keys.onEscapePressed: page.navRequested()
        Keys.onReturnPressed: page.activateRow(currentIndex)
        Keys.onEnterPressed: page.activateRow(currentIndex)

        delegate: Rectangle {
            id: rowItem
            required property int index
            required property var modelData
            readonly property bool current: ListView.isCurrentItem && acctList.activeFocus
            width: acctList.width
            height: 80
            radius: 10
            color: current ? "#2b2b2b" : "#181818"
            border.width: current ? 2 : 0
            border.color: "#3ea6ff"

            Avatar {
                visible: rowItem.modelData.kind === "account"
                x: 16; anchors.verticalCenter: parent.verticalCenter
                width: 56; height: 56
                source: rowItem.modelData.kind === "account" ? rowItem.modelData.avatarUrl : ""
                signedIn: true
            }
            Text {
                anchors { left: parent.left; leftMargin: rowItem.modelData.kind === "account" ? 92 : 28
                          right: parent.right; rightMargin: 90; verticalCenter: parent.verticalCenter }
                elide: Text.ElideRight
                color: rowItem.modelData.kind === "signout" ? "#ff8a80" : "white"
                font.pixelSize: 26
                text: rowItem.modelData.kind === "account"
                          ? (rowItem.modelData.name.length > 0 ? rowItem.modelData.name : Loc.t("Аккаунт"))
                    : rowItem.modelData.kind === "add" ? Loc.t("Добавить аккаунт")
                    : Loc.t("Выйти из текущего аккаунта")
            }
            Text {
                visible: rowItem.modelData.kind === "account" && rowItem.modelData.active
                anchors { right: parent.right; rightMargin: 24; verticalCenter: parent.verticalCenter }
                color: "#3ea6ff"
                font.pixelSize: 22
                text: Loc.t("Активный")
            }
            TapHandler { onTapped: { acctList.currentIndex = rowItem.index; page.activateRow(rowItem.index) } }
        }
    }

    function activateRow(i) {
        const row = rows[i]
        if (!row) return
        if (row.kind === "account") auth.selectChannel(row.id, row.pageId)
        else if (row.kind === "add") auth.addAccount()
        else auth.signOut()
    }
}
