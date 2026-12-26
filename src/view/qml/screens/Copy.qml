import QtQuick

import "screens.js" as Screens

// A page off a worn-out copier. The light goes by once and prints the line, and
// where the paper was moved the letters slip. Words that come one by one are printed on the
// empty page the light leaves.
Item {
    id: root

    required property var s
    readonly property real lead: 0.12

    component Page: Plate {
        id: page

        readonly property real seed: ((page.n % 11) + 11) % 11 + 1

        s: root.s
        softBy: 1.6

        Poster {
            x: 80
            y: 70
            width: root.width - 160
            height: root.height - 140
            gap: 34
            text: root.s.capitals(page.text)
            pieces: page.capitals
            tone: page.tone
            onRowsChanged: page.renew()
        }
    }

    Page { id: even; index: 0 }
    Page { id: other; index: 1 }

    component Sheet: Print {
        id: sheet

        ShaderEffect {
            anchors.fill: parent
            blending: false

            property var words: sheet.page.soft
            property vector2d room: Qt.vector2d(root.width, root.height)
            property real seed: sheet.page.seed

            fragmentShader: "qrc:/lw/view/screen_page.frag.qsb"
        }
    }

    Sheet { id: evenSheet; page: even }
    Sheet { id: otherSheet; page: other }

    readonly property var on: root.s.k % 2 ? other : even

    ShaderEffect {
        anchors.fill: parent
        blending: false

        property color paper: root.s.options.background
        property color toner: root.s.options.lyrics
        property vector4d told: root.on.told
        property var now: root.s.k % 2 ? otherSheet.picture : evenSheet.picture
        property var was: root.s.k % 2 ? evenSheet.picture : otherSheet.picture
        property vector2d room: Qt.vector2d(root.width, root.height)
        property real bar: Screens.clamp(root.on.age / 0.3)

        fragmentShader: "qrc:/lw/view/screen_copy.frag.qsb"
    }
}
