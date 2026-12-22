import QtQuick
import QtQuick.Shapes

// A concert ticket on printed stock: the cover running off its left edge, the
// song and its singer and the words beside it, under a band in the cover's
// colour. The fine waves of line-work under them are what tickets carry
// against copying. Past the perforation is the stub, with today's date, the
// time, a barcode and a number, which belong to the song: the same song is
// always the same ticket.
CardPlate {
    id: look

    look: "ticket"
    telling: true

    readonly property color red: look.inked(0.5, 0.54, "#cf4655")

    // A run of numbers from the song's name, for the bars and the number.
    readonly property var drawn: {
        let seed = 12;
        for (let i = 0; i < look.title.length; ++i) {
            seed = (seed * 31 + look.title.charCodeAt(i)) % 2147483647;
        }
        const run = [];
        for (let i = 0; i < 160; ++i) {
            seed = (seed * 48271 + 11) % 2147483647;
            run.push(seed / 2147483647);
        }
        return run;
    }

    CardPaper {
        anchors.fill: parent
        unit: look.u
        seed: 8
        base: "#fdf3e1"
        clouds: 5
        grain: 4
        fibres: 24
    }

    // The stub is a shade darker, most at the tear.
    Rectangle {
        x: look.at(884)
        width: look.w - x
        height: look.h
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: Qt.rgba(0.59, 0.37, 0.2, 0.2) }
            GradientStop { position: 0.26; color: Qt.rgba(0.67, 0.43, 0.24, 0.1) }
            GradientStop { position: 1.0; color: Qt.rgba(0.67, 0.43, 0.24, 0.1) }
        }
    }

    // The line-work.
    Shape {
        x: look.at(400)
        y: look.at(14)
        width: look.at(780)
        height: look.at(416)
        opacity: 0.22

        ShapePath {
            strokeWidth: Math.max(0.6, 0.75 * look.u)
            strokeColor: look.red
            fillColor: "transparent"

            PathSvg {
                path: {
                    let d = "";
                    for (let j = 0; j < 30; ++j) {
                        for (let x = 0; x <= 780; x += 10) {
                            const swell = Math.sin(x / 780 * Math.PI);
                            const y = 250 + Math.sin(x / 62 + j * 0.105) * (60 + j * 2.1) * (0.45 + 0.55 * swell)
                                      + Math.sin(x / 23 + j * 0.21) * 13;
                            d += (x === 0 ? "M" : "L") + (x * look.u).toFixed(1) + " " + (y * look.u).toFixed(1);
                        }
                    }
                    return d;
                }
            }
        }
    }

    CardCover {
        width: look.at(400)
        height: look.h
        art: look.art
        colour: look.base
    }
    Rectangle {
        x: look.at(382)
        width: look.at(400) - x
        height: look.h
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: 1.0; color: Qt.rgba(0.12, 0.03, 0.12, 0.36) }
        }
    }

    Rectangle {
        x: look.at(400)
        width: look.w - x
        height: look.px(14)
        color: look.red
    }

    CardType {
        u: look.u
        x: look.at(438)
        width: look.at(420)
        down: 42
        tall: 36
        size: 27
        text: look.title
        color: "#2a2420"
        font.family: "Bahnschrift"
        font.weight: Font.Bold
    }
    CardType {
        u: look.u
        x: look.at(438)
        width: look.at(420)
        down: 77
        tall: 28
        size: 20
        text: look.artist
        color: "#6f6357"
        font.family: "Bahnschrift"
    }

    // The stub.
    component Named: Item {
        id: named

        property string name: ""
        property string says: ""
        property real down: 0

        CardType {
            u: look.u
            x: look.at(924)
            width: look.at(130)
            down: named.down
            tall: 22
            size: 16
            text: named.name
            color: "#7d6c5b"
            font.family: "Bahnschrift"
        }
        CardType {
            u: look.u
            x: look.at(924)
            width: look.at(130)
            down: named.down + 21
            tall: 33
            size: 26
            text: named.says
            color: "#2a2420"
            font.family: "Bahnschrift"
            font.weight: Font.DemiBold
        }
    }
    Named {
        name: "Date"
        says: Qt.formatDate(look.now, "dd.MM.yy")
        down: 44
    }
    Named {
        name: "Time"
        says: Qt.formatTime(look.now, "HH:mm")
        down: 118
    }

    Shape {
        x: look.w - look.at(100)
        y: look.at(48)
        width: look.at(66)
        height: look.at(334)
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeWidth: -1
            fillColor: "#241d19"

            PathSvg {
                path: {
                    let d = "";
                    let y = 0;
                    const wide = (66 * look.u).toFixed(1);
                    for (let i = 0; y < 334 && i < 158; i += 2) {
                        const tall = Math.min([2, 2, 3.5, 5][Math.floor(look.drawn[i] * 4)], 334 - y);
                        const from = (y * look.u).toFixed(2);
                        const to = ((y + tall) * look.u).toFixed(2);
                        d += "M0 " + from + "L" + wide + " " + from + "L" + wide + " " + to + "L0 " + to + "Z";
                        y += tall + [2, 2, 3.5][Math.floor(look.drawn[i + 1] * 3)];
                    }
                    return d;
                }
            }
        }
    }

    CardInk {
        anchors.fill: parent
        unit: look.u
        fine: look.fine
        wear: 0.9

        CardType {
            u: look.u
            x: look.at(924)
            width: look.at(150)
            down: 342
            tall: 50
            size: 34
            spaced: 0.06
            text: String(100000 + Math.floor(look.drawn[3] * 899999))
            color: Qt.darker(look.red, 1.08)
            font.family: "Oswald"
            font.weight: Font.Medium
        }
    }

    // The thickness of the card, at its top and its foot.
    Rectangle {
        width: look.w
        height: 1
        color: Qt.rgba(1, 1, 1, 0.75)
    }
    Rectangle {
        y: look.h - height
        width: look.w
        height: look.px(1.5)
        color: Qt.rgba(0.35, 0.2, 0.08, 0.3)
    }
}
