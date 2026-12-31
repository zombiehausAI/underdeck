import QtQuick

// The tiles that hold the user's own notes, or talk to a service they connect.
Loader {
    id: tile

    required property Theme theme
    required property string kind
    signal open(string kind)

    sourceComponent: ({ notes: noteTile, home: homeTile, friends: friendTile, rgb: rgbTile })[kind]

    Component { id: noteTile; NotesTile { theme: tile.theme; onOpen: tile.open("notes") } }
    Component { id: homeTile; HomeTile { theme: tile.theme; onOpen: tile.open("home") } }
    Component { id: friendTile; FriendsTile { theme: tile.theme; onOpen: tile.open("friends") } }
    Component { id: rgbTile; RgbTile { theme: tile.theme; onOpen: tile.open("rgb") } }
}
