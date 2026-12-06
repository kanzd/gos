/* GOS installer slideshow: shown while GOS is being copied to the disk. */
import QtQuick 2.0
import calamares.slideshow 1.0

Presentation {
    id: presentation

    Timer {
        interval: 7000
        running: presentation.activatedInCalamares
        repeat: true
        onTriggered: presentation.goToNextSlide()
    }

    component GosSlide: Slide {
        property string picture
        property string heading
        property string body
        Image { anchors.fill: parent; source: picture; fillMode: Image.PreserveAspectCrop; smooth: true }
        Rectangle { anchors.fill: parent
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#10000000" }
                GradientStop { position: 1.0; color: "#C0000000" } } }
        Column {
            anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
            anchors.margins: 40; spacing: 10
            Text { text: heading; color: "white"; font.pixelSize: 30; font.weight: Font.Bold; font.family: "Inter" }
            Text { text: body; color: "#E6E8F0"; font.pixelSize: 17; font.family: "Inter"
                   wrapMode: Text.WordWrap; width: parent.width }
        }
    }

    GosSlide { picture: "slide1.jpg"; heading: "Welcome to GOS"
               body: "Clean, fast and light enough for every PC. Sit back while GOS is installed." }
    GosSlide { picture: "slide2.jpg"; heading: "Make it yours"
               body: "Settings lets you choose light or dark mode, accent colours, wallpapers, the Dock, animations and the lock screen." }
    GosSlide { picture: "slide3.jpg"; heading: "Browse with Cove"
               body: "Cove is the GOS web browser. LibreOffice opens Word, Excel and PowerPoint files." }
    GosSlide { picture: "slide4.jpg"; heading: "Find anything"
               body: "Press Super+Space for Spotlight, F4 for Launchpad and Super+Tab to switch apps." }
    GosSlide { picture: "slide5.jpg"; heading: "Windows apps too"
               body: "Double-click a .exe file and GOS will try to run it with Wine." }

    function onActivate() { presentation.currentSlide = 0 }
    function onLeave() { }
}
