// SPDX-FileCopyrightText: 2026 Neal Haas <neal.haas@proton.me>
// SPDX-License-Identifier: GPL-2.0-or-later

// In Plasma Bigscreen, a window that waits for an answer, such as a password prompt from another
// program, must not end up behind a full-screen app: with only a remote there is no way to reach it.
// This happens when the prompt opens just before a full-screen window, for example when a browser
// asks for the wallet while it starts. Whenever another window takes the focus while such a window
// is open, the focus goes back to it, and it comes back if it was minimized, such as by Home.

// Modal windows without a parent; dialogs with a parent are already kept above it by KWin
function waitsForAnswer(window) {
    return window && window.modal && !window.transient && !window.deleted;
}

function bringToFront(window) {
    if (window.minimized) {
        window.minimized = false;
    }
    workspace.activeWindow = window;
}

function newestWaiting(except) {
    const order = workspace.stackingOrder;
    for (let i = order.length - 1; i >= 0; --i) {
        if (order[i] !== except && waitsForAnswer(order[i])) {
            return order[i];
        }
    }
    return null;
}

workspace.windowAdded.connect(window => {
    if (waitsForAnswer(window)) {
        bringToFront(window);
    }
});

workspace.windowActivated.connect(window => {
    if (!window || waitsForAnswer(window)) {
        return;
    }
    const waiting = newestWaiting(window);
    if (waiting) {
        bringToFront(waiting);
    }
});
