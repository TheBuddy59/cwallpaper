import "./workshopParser.js" as Workshop
import QtQuick
import QtQuick.Layouts
import Quickshell
import Quickshell.Io
import Quickshell.Wayland

ShellRoot {
    id: root

    // Your final memory-efficient array model
    property var wallpaperList: []
    property var home: Quickshell.env("HOME")
    property var procResponce: proc.text

    Component.onCompleted: {
        var tempwallpaperList = Workshop.loadMetadata();
        var templist = Workshop.loadWallpaperEngineId();
        root.wallpaperList = tempwallpaperList.concat(Workshop.parseProjectJsons(templist, singleWorker));
    }

    Process {
        id: proc

        running: false

        stdout: StdioCollector {
            onStreamFinished: procResponce = this.text()
        }

    }

    // Internal array to hold your workshop IDs
    FileView {
        id: singleWorker

        blockAllReads: true
    }

    PanelWindow {
        readonly property int screenwidth: Screen.width
        readonly property int pixelSize: 20
        required property var modelData
        readonly property int rspace: 10
        property var ccolor: "red"

        WlrLayershell.keyboardFocus: WlrKeyboardFocus.OnDemand
        focusable: false
        aboveWindows: false
        //color: "#80000000"
        color: "transparent"
        width: rect.width
        height: rect.height

        anchors {
            top: false
            bottom: false
            left: false
            right: false
        }

        Rectangle {
            id: rect

            //color: "#B0000000"
            color: "red"
            radius: 15
            width: 1200
            height: 820
            Keys.onPressed: {
                if (event.key === Qt.Key_Up)
                    gv.moveCurrentIndexUp();
                else if (event.key === Qt.Key_Down)
                    gv.moveCurrentIndexDown();
                else if (event.key === Qt.Key_Left)
                    gv.moveCurrentIndexLeft();
                else if (event.key === Qt.Key_Right)
                    gv.moveCurrentIndexRight();
            }

            // Example layout rendering the items
            GridView {
                id: gv

                anchors.margins: 15
                cellWidth: (rect.width - 30) / 6
                cellHeight: 200
                anchors.fill: parent
                model: root.wallpaperList
                keyNavigationEnabled: true
                keyNavigationWraps: true

                delegate: Item {
                    id: dr

                    implicitWidth: gv.cellWidth
                    implicitHeight: gv.cellHeight

                    Rectangle {
                        implicitWidth: parent.implicitWidth
                        implicitHeight: parent.implicitHeight

                        Image {
                            // modelData maps cleanly to your JS object keys
                            height: parent.implicitHeight
                            width: parent.implicitWidth
                            source: "file://" + modelData.preview
                            fillMode: Image.PreserveAspectFit

                            MouseArea {
                                // Action to be performed when the delegate is clicked
                                // Action to be performed when the mouse leaves the delegate

                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: {
                                }
                                onEntered: {
                                    // Action to be performed when the mouse enters the delegate
                                    gv.currentIndex = index
                                    // gv.currentIndex = index;
                                }
                                onExited: {
                                }
                            }

                            Text {
                                id: modeltext

                                width: parent.width
                                height: parent.height
                                text: modelData.nickname
                                style: Text.Outline
                                styleColor: "red"
                                color: gv.currentIndex == index ? "red" : "white"
                                font.pixelSize: 12
                                elide: Text.ElideRight
                                horizontalAlignment: Text.AlignHCenter
                            }

                        }

                    }

                }

            }

        }

    }

}
