import QtQuick

// One of a screen's two turns as pictures for a shader: the words, and the same
// words softened, each drawn once. They are drawn while the turn is only being
// made ready, so that nothing is left to draw at the moment it comes on.
//
// What is put in here is what is drawn, and has to say when it has changed.
Said {
    id: root

    default property alias words: sheet.data

    readonly property alias picture: source
    readonly property alias soft: near.picture
    readonly property alias wide: far.picture

    // How soft the two softer ones are, in units; nothing where there is none.
    property real softBy: 0
    property real wideBy: 0
    // Whether the words may be looked at from farther off than they are.
    property bool distant: false

    // For whoever makes something more of it.
    signal renewed()

    function renew() {
        source.scheduleUpdate();
        near.renew();
        far.renew();
        root.renewed();
    }

    rests: true
    visible: true
    opacity: 1
    // The same words again are still another line.
    onNChanged: root.renew()
    onWidthChanged: root.renew()
    onHeightChanged: root.renew()

    Item {
        id: sheet

        anchors.fill: parent
        visible: false
    }

    ShaderEffectSource {
        id: source

        sourceItem: sheet
        live: false
        visible: false
        mipmap: root.distant || root.softBy > 0 || root.wideBy > 0
        smooth: true
        textureSize: Qt.size(Math.max(1, Math.ceil(root.width * root.s.pixel)),
                             Math.max(1, Math.ceil(root.height * root.s.pixel)))
    }

    Soft {
        id: near
        width: root.width
        height: root.height
        source: source
        by: root.softBy
        pixel: root.s.pixel
    }

    Soft {
        id: far
        width: root.width
        height: root.height
        source: source
        by: root.wideBy
        pixel: root.s.pixel
    }

    // A picture is only drawn once something shows it. This does, in a corner
    // and too faintly to be seen.
    Repeater {
        model: [source, root.softBy > 0 ? near.picture : null, root.wideBy > 0 ? far.picture : null]

        delegate: ShaderEffect {
            required property var modelData
            property var source: modelData

            width: 1
            height: 1
            visible: modelData !== null
            opacity: 0.0015
        }
    }
}
