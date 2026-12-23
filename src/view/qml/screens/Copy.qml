import QtQuick

import "screens.js" as Screens

// A page off a worn-out copier. The light goes by once and prints the line, and
// where the paper was moved the letters slip.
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
            onRowsChanged: page.renew()
        }
    }

    Page { id: even; index: 0 }
    Page { id: other; index: 1 }

    component Sheet: Print {
        id: sheet

        colours: [root.s.options.background, root.s.options.lyrics]

        ShaderEffect {
            anchors.fill: parent
            blending: false

            property var words: sheet.page.soft
            property color paper: root.s.options.background
            property color toner: root.s.options.lyrics
            property vector2d room: Qt.vector2d(root.width, root.height)
            property real seed: sheet.page.seed

            fragmentShader: "qrc:/lw/view/screen_page.frag.qsb"
        }
    }

    Sheet { id: evenSheet; page: even }
    Sheet { id: otherSheet; page: other }

    ShaderEffect {
        anchors.fill: parent
        blending: false

        property var now: root.s.k % 2 ? otherSheet.picture : evenSheet.picture
        property var was: root.s.k % 2 ? evenSheet.picture : otherSheet.picture
        property vector2d room: Qt.vector2d(root.width, root.height)
        property real bar: Screens.clamp((root.s.k % 2 ? other : even).age / 0.3)

        fragmentShader: "qrc:/lw/view/screen_copy.frag.qsb"
    }
}
