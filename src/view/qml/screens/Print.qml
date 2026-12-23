import QtQuick

// What a shader makes of a plate, worked out once for each line and kept as a
// picture: paper, paint and dirt that stand still are too much to work out again
// for every frame. Made ahead of time, like the plate itself.
Item {
    id: root

    required property var page
    // Whatever else it is made from: made again when that is another.
    property var colours: null
    onColoursChanged: kept.scheduleUpdate()

    default property alias effect: sheet.data

    readonly property alias picture: kept

    width: root.page.width
    height: root.page.height

    Item {
        id: sheet

        anchors.fill: parent
        visible: false
    }

    ShaderEffectSource {
        id: kept

        sourceItem: sheet
        live: false
        visible: false
        textureSize: Qt.size(Math.max(1, Math.ceil(root.width * root.page.s.pixel)),
                             Math.max(1, Math.ceil(root.height * root.page.s.pixel)))
    }

    Connections {
        target: root.page
        function onRenewed() { kept.scheduleUpdate(); }
    }

    ShaderEffect {
        property var source: kept

        width: 1
        height: 1
        opacity: 0.0015
    }
}
