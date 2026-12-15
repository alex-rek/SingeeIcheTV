// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// Drawn pictograms for the settings cards that have no bitmap icon: "sponsorblock" (shield with a play mark) and "dearrow".
Canvas {
    id: glyph
    property string kind: "sponsorblock"
    property color fg: "#ffffff"
    onKindChanged: requestPaint()
    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const w = width, h = height
        ctx.lineWidth = w * 0.05
        ctx.strokeStyle = glyph.fg
        ctx.fillStyle = glyph.fg
        if (kind === "sponsorblock") {
            ctx.beginPath()
            ctx.moveTo(w * 0.5, h * 0.04)
            ctx.quadraticCurveTo(w * 0.8, h * 0.2, w * 0.95, h * 0.2)
            ctx.quadraticCurveTo(w * 0.95, h * 0.75, w * 0.5, h * 0.97)
            ctx.quadraticCurveTo(w * 0.05, h * 0.75, w * 0.05, h * 0.2)
            ctx.quadraticCurveTo(w * 0.2, h * 0.2, w * 0.5, h * 0.04)
            ctx.closePath()
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(w * 0.38, h * 0.3)
            ctx.lineTo(w * 0.7, h * 0.5)
            ctx.lineTo(w * 0.38, h * 0.7)
            ctx.closePath()
            ctx.fill()
        } else if (kind === "live") {
            ctx.beginPath(); ctx.arc(w / 2, h / 2, w * 0.14, 0, Math.PI * 2); ctx.fill()
            for (const r of [0.3, 0.46]) {
                ctx.beginPath(); ctx.arc(w / 2, h / 2, w * r, -0.7, 0.7); ctx.stroke()
                ctx.beginPath(); ctx.arc(w / 2, h / 2, w * r, Math.PI - 0.7, Math.PI + 0.7); ctx.stroke()
            }
        } else if (kind === "kids") {
            ctx.beginPath()
            for (let i = 0; i < 10; ++i) {
                const a = -Math.PI / 2 + i * Math.PI / 5, r = (i % 2 === 0 ? 0.48 : 0.22) * w
                ctx.lineTo(w / 2 + Math.cos(a) * r, h / 2 + Math.sin(a) * r)
            }
            ctx.closePath(); ctx.fill()
        } else if (kind === "sports") {
            ctx.beginPath(); ctx.arc(w / 2, h / 2, w * 0.46, 0, Math.PI * 2); ctx.stroke()
            ctx.beginPath(); ctx.moveTo(w * 0.04, h / 2); ctx.lineTo(w * 0.96, h / 2); ctx.stroke()
            ctx.beginPath(); ctx.arc(w * 0.0, h / 2, w * 0.4, -1.0, 1.0); ctx.stroke()
            ctx.beginPath(); ctx.arc(w * 1.0, h / 2, w * 0.4, Math.PI - 1.0, Math.PI + 1.0); ctx.stroke()
        } else if (kind === "music") {
            ctx.beginPath(); ctx.arc(w * 0.22, h * 0.76, w * 0.17, 0, Math.PI * 2); ctx.fill()
            ctx.fillRect(w * 0.32, h * 0.1, w * 0.1, h * 0.62)
            ctx.beginPath(); ctx.moveTo(w * 0.42, h * 0.1); ctx.quadraticCurveTo(w * 0.9, h * 0.2, w * 0.7, h * 0.55)
            ctx.quadraticCurveTo(w * 0.78, h * 0.3, w * 0.42, h * 0.3); ctx.closePath(); ctx.fill()
        } else {
            ctx.beginPath(); ctx.arc(w / 2, h / 2, w * 0.46, 0, Math.PI * 2); ctx.fill()
            ctx.fillStyle = "#9a9a9a"
            ctx.beginPath(); ctx.arc(w / 2, h / 2, w * 0.3, 0, Math.PI * 2); ctx.fill()
            ctx.fillStyle = "#3a3a3a"
            ctx.beginPath(); ctx.arc(w / 2, h / 2, w * 0.14, 0, Math.PI * 2); ctx.fill()
        }
    }
}
