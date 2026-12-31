import QtQuick

// A sideways swipe over an area. Taps still reach what is under it; a swipe takes the finger
// over from a button, so that nothing is pressed by swiping across it.
Item {
    id: swiper

    signal swiped(int direction) // 1 towards the next page, -1 back

    DragHandler {
        property real moved: 0

        target: null
        // A mouse has the page dots. Watching it here would swallow its clicks on the cards.
        acceptedDevices: PointerDevice.TouchScreen
        yAxis.enabled: false
        onActiveTranslationChanged: {
            if (active)
                moved = activeTranslation.x;
        }
        onActiveChanged: {
            if (!active && Math.abs(moved) > 80)
                swiper.swiped(moved < 0 ? 1 : -1);
            if (!active)
                moved = 0;
        }
    }
}
